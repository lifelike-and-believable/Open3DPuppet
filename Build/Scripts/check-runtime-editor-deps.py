#!/usr/bin/env python3
"""Check that runtime, graph node and editor UI code stay in their own modules.

The rule (ADR 0002, ADR 0014): editor UI lives in modules of Type "Editor"
(Open3DPuppetEditor, Open3DPuppetTests), and Blueprint and animation graph
nodes in modules of Type "UncookedOnly" (Open3DPuppetUncookedOnly). A module whose
.uplugin Type is a runtime type (Runtime, RuntimeNoCommandlet, ClientOnly, ...)
must not

  1. name an editor-only or Slate module in its Build.cs, anywhere in the file
     (a Target.bBuildEditor block included), or
  2. #include an editor-only or Slate header in its sources (.h, .cpp, .inl),
     WITH_EDITOR-guarded or not.

A module of Type "UncookedOnly" must not name an editor UI module in its
Build.cs: it also loads when the uncooked editor runs as a game (-game), which
has no editor UI. A module of Type "Editor" must not declare a graph node
(UAnimGraphNode_*, UK2Node_*): it does not load there, so a Blueprint that uses
the node would not either, and the engine warns about such a node when the
Blueprint compiles.

Build.cs files are checked by their string literals, after comments are
removed, so a comment that names a module is fine. InputCore is not on the
list: it is a runtime module. A line that must stay can carry
"o3d-allow-editor-dependency: <reason>"; the reason is required. Nothing uses
that marker today.

Not checked: ThirdParty/ directories, and module directories that have no
.uplugin entry.

Plugins checked by default: ProjectSandbox/Plugins/Open3DPuppet. Pass
--plugin-dir (repeatable) to check others.

Python 3.8 or later, standard library only. Exit codes: 0 no violation; 1 at
least one violation; 2 bad input (no .uplugin, unreadable file). --self-test
runs the check against small generated plugins, one clean and one that breaks
each rule once, and exits 0 only if it passes the clean one and fails the bad
one.
"""

import argparse
import json
import os
import re
import shutil
import sys
import tempfile

REPO_ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
DEFAULT_PLUGIN_DIRS = [
    os.path.join(REPO_ROOT, "ProjectSandbox", "Plugins", "Open3DPuppet"),
]

# .uplugin module types that are built into games (UBT's ModuleHostType values).
RUNTIME_TYPES = {
    "Runtime",
    "RuntimeNoCommandlet",
    "RuntimeAndProgram",
    "CookedOnly",
    "ClientOnly",
    "ClientOnlyNoCommandlet",
    "ServerOnly",
}

# Engine modules a runtime module must not depend on. Slate and SlateCore are here because the
# plugin's runtime modules have no UI (ADR 0002); AppFramework is Slate application widgets.
FORBIDDEN_MODULES = {
    # AnimGraph holds the editor side of AnimGraph nodes (UAnimGraphNode_*); Persona is the
    # animation editor. The puppet's graph node lives in Open3DPuppetUncookedOnly.
    "AnimGraph",
    "AppFramework",
    "AssetDefinition",
    "AssetTools",
    "BlueprintGraph",
    "Blutility",
    "ContentBrowser",
    # The Control Rig adapter's runtime module uses ControlRig and RigVM only (ADR 0010).
    "ControlRigDeveloper",
    "ControlRigEditor",
    "DetailCustomizations",
    "EditorFramework",
    "EditorStyle",
    "EditorSubsystem",
    "EditorWidgets",
    "GraphEditor",
    "Kismet",
    "KismetWidgets",
    "LevelEditor",
    "LiveLinkEditor",
    "MainFrame",
    "Persona",
    # The physics module's runtime side is PhysicsControl alone (ADR 0011).
    "PhysicsControlEditor",
    "PhysicsControlUncookedOnly",
    "PropertyEditor",
    "Slate",
    "SlateCore",
    "ToolMenus",
    "ToolWidgets",
    "UMGEditor",
    "UnrealEd",
    "WorkspaceMenuStructure",
}

# Headers from those modules. Exact names (compared against the last path component too).
FORBIDDEN_HEADERS = {
    "DetailCategoryBuilder.h",
    "DetailLayoutBuilder.h",
    "DetailWidgetRow.h",
    "Editor.h",
    "EditorStyleSet.h",
    "IDetailChildrenBuilder.h",
    "IDetailCustomization.h",
    "IDetailGroup.h",
    "IDetailsView.h",
    "IPropertyTypeCustomization.h",
    "LevelEditor.h",
    "PropertyCustomizationHelpers.h",
    "PropertyEditorModule.h",
    "PropertyHandle.h",
    "ScopedTransaction.h",
    "Slate.h",
    "SlateBasics.h",
    "SlateCore.h",
    "SlateExtras.h",
    "ToolMenus.h",
    "UnrealEd.h",
    "UnrealEdGlobals.h",
}

# Header path prefixes from those modules.
FORBIDDEN_HEADER_PREFIXES = (
    "Editor/",
    "EditorFramework/",
    "Framework/Application/",
    "Framework/Commands/",
    "Framework/Docking/",
    "Framework/MultiBox/",
    "Framework/Notifications/",
    "Kismet2/",
    "Styling/AppStyle",
    "Styling/SlateStyle",
    "Subsystems/EditorSubsystem",
    "Toolkits/",
    "Widgets/",
)

# Engine modules for editor windows, menus and asset types, which an UncookedOnly module must not
# depend on (ADR 0014). SlateCore is not here: every AnimGraph node links it.
EDITOR_UI_MODULES = {
    "AssetDefinition",
    "AssetTools",
    "ContentBrowser",
    "DetailCustomizations",
    "LevelEditor",
    "MainFrame",
    "PropertyEditor",
    "Slate",
    "ToolMenus",
    "ToolWidgets",
    "WorkspaceMenuStructure",
}

SOURCE_EXTENSIONS = (".h", ".cpp", ".inl")
ALLOW_MARKER = re.compile(r"o3d-allow-editor-dependency:\s*(\S.*)?$")
INCLUDE_RE = re.compile(r'^\s*#\s*include\s*[<"]([^">]+)[">]')
GRAPH_NODE_RE = re.compile(r"^\s*class\s+(?:\w+_API\s+)?(U(?:AnimGraphNode|K2Node)_\w+)[^;]*$")
STRING_RE = re.compile(r'"((?:[^"\\\n]|\\.)*)"')


class InputError(Exception):
    pass


def read_text(path):
    try:
        with open(path, encoding="utf-8-sig", errors="replace") as f:
            return f.read()
    except OSError as e:
        raise InputError("cannot read {}: {}".format(path, e))


def module_types(plugin_dir):
    """The .uplugin modules, as (name, Type) pairs in the descriptor's order."""
    uplugins = [n for n in os.listdir(plugin_dir) if n.endswith(".uplugin")]
    if len(uplugins) != 1:
        raise InputError("expected one .uplugin in {}, found {}".format(plugin_dir, len(uplugins)))
    try:
        descriptor = json.loads(read_text(os.path.join(plugin_dir, uplugins[0])))
    except ValueError as e:
        raise InputError("cannot parse {}: {}".format(uplugins[0], e))
    return [(entry["Name"], entry.get("Type")) for entry in descriptor.get("Modules", [])]


def strip_cs_comments(line, in_block):
    """Remove // and /* */ comments from one C# line, keeping string literals. Returns (text, in_block)."""
    out = []
    i = 0
    in_string = False
    while i < len(line):
        c = line[i]
        if in_block:
            if line.startswith("*/", i):
                in_block = False
                i += 2
            else:
                i += 1
            continue
        if in_string:
            out.append(c)
            if c == "\\" and i + 1 < len(line):
                out.append(line[i + 1])
                i += 2
                continue
            if c == '"':
                in_string = False
            i += 1
            continue
        if c == '"':
            in_string = True
            out.append(c)
            i += 1
            continue
        if line.startswith("//", i):
            break
        if line.startswith("/*", i):
            in_block = True
            i += 2
            continue
        out.append(c)
        i += 1
    return "".join(out), in_block


def allowed(line, violations, path, number):
    """True when the line carries the allow marker with a reason; a marker without one is itself a violation."""
    match = ALLOW_MARKER.search(line)
    if not match:
        return False
    if not (match.group(1) or "").strip():
        violations.append("{}:{}: o3d-allow-editor-dependency needs a reason".format(path, number))
    return True


def check_build_cs(path, rel, forbidden, message, violations):
    in_block = False
    for number, raw in enumerate(read_text(path).splitlines(), 1):
        code, in_block = strip_cs_comments(raw, in_block)
        for literal in STRING_RE.findall(code):
            if literal in forbidden and not allowed(raw, violations, rel, number):
                violations.append("{}:{}: {} \"{}\"".format(rel, number, message, literal))


def forbidden_header(header):
    name = header.replace("\\", "/")
    if name in FORBIDDEN_HEADERS or name.rsplit("/", 1)[-1] in FORBIDDEN_HEADERS:
        return True
    return name.startswith(FORBIDDEN_HEADER_PREFIXES)


def source_lines(module_dir, plugin_dir):
    """Every line of the module's own sources, as (path from the plugin root, line number, line)."""
    for root, dirs, files in os.walk(module_dir):
        dirs[:] = sorted(d for d in dirs if d != "ThirdParty")
        for name in sorted(files):
            if not name.endswith(SOURCE_EXTENSIONS):
                continue
            path = os.path.join(root, name)
            rel = os.path.relpath(path, plugin_dir).replace(os.sep, "/")
            for number, line in enumerate(read_text(path).splitlines(), 1):
                yield rel, number, line


def check_includes(module_dir, plugin_dir, violations):
    for rel, number, line in source_lines(module_dir, plugin_dir):
        match = INCLUDE_RE.match(line)
        if match and forbidden_header(match.group(1)) and not allowed(line, violations, rel, number):
            violations.append("{}:{}: runtime module includes editor-only header \"{}\"".format(rel, number, match.group(1)))


def check_no_graph_nodes(module_dir, plugin_dir, violations):
    for rel, number, line in source_lines(module_dir, plugin_dir):
        match = GRAPH_NODE_RE.match(line)
        if match:
            violations.append("{}:{}: Editor module declares graph node {}; it belongs in an UncookedOnly module".format(rel, number, match.group(1)))


def check(plugin_dir):
    """Returns (violations, checked module names)."""
    violations = []
    checked = []
    for module, module_type in module_types(plugin_dir):
        module_dir = os.path.join(plugin_dir, "Source", module)
        if module_type == "Editor":
            check_no_graph_nodes(module_dir, plugin_dir, violations)
        elif module_type in RUNTIME_TYPES or module_type == "UncookedOnly":
            build_cs = os.path.join(module_dir, module + ".Build.cs")
            rel = os.path.relpath(build_cs, plugin_dir).replace(os.sep, "/")
            if not os.path.isfile(build_cs):
                raise InputError("module {} has no {}".format(module, rel))
            if module_type == "UncookedOnly":
                check_build_cs(build_cs, rel, EDITOR_UI_MODULES, "UncookedOnly module depends on editor UI module", violations)
            else:
                check_build_cs(build_cs, rel, FORBIDDEN_MODULES, "runtime module depends on editor-only module", violations)
                check_includes(module_dir, plugin_dir, violations)
        else:
            continue
        checked.append("{} ({})".format(module, module_type))
    return violations, checked


def write(path, text):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", encoding="utf-8") as f:
        f.write(text)


def make_fixture(root, bad):
    """A runtime module, an editor module that may use Slate, and an UncookedOnly module for a graph node."""
    write(os.path.join(root, "Fixture.uplugin"), json.dumps({"Modules": [
        {"Name": "FixtureRuntime", "Type": "Runtime"},
        {"Name": "FixtureUncookedOnly", "Type": "UncookedOnly"},
        {"Name": "FixtureEditor", "Type": "Editor"},
    ]}))
    deps = '"Core", "Engine"' + (', "UnrealEd"' if bad else "")
    write(os.path.join(root, "Source", "FixtureRuntime", "FixtureRuntime.Build.cs"),
          '// "Slate" in a comment is fine\nPrivateDependencyModuleNames.AddRange(new string[] { ' + deps + ' });\n')
    include = '#include "Widgets/SCompoundWidget.h"\n' if bad else '#include "CoreMinimal.h"\n'
    write(os.path.join(root, "Source", "FixtureRuntime", "Private", "Fixture.cpp"), include)
    write(os.path.join(root, "Source", "FixtureRuntime", "ThirdParty", "lib", "Vendored.h"), '#include "Editor.h"\n')
    write(os.path.join(root, "Source", "FixtureEditor", "FixtureEditor.Build.cs"),
          'PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "UnrealEd" });\n')
    write(os.path.join(root, "Source", "FixtureEditor", "Private", "Panel.cpp"), '#include "Widgets/SCompoundWidget.h"\n')
    deps = '"AnimGraph", "BlueprintGraph", "UnrealEd"' + (', "PropertyEditor"' if bad else "")
    write(os.path.join(root, "Source", "FixtureUncookedOnly", "FixtureUncookedOnly.Build.cs"),
          'PrivateDependencyModuleNames.AddRange(new string[] { ' + deps + ' });\n')
    node = "UCLASS()\nclass UAnimGraphNode_Fixture : public UAnimGraphNode_Base\n{\n};\n"
    node_module = "FixtureEditor" if bad else "FixtureUncookedOnly"
    write(os.path.join(root, "Source", node_module, "Private", "AnimGraphNode_Fixture.h"), node)


def self_test():
    root = tempfile.mkdtemp(prefix="o3d-editor-deps-")
    try:
        clean = os.path.join(root, "clean")
        bad = os.path.join(root, "bad")
        make_fixture(clean, bad=False)
        make_fixture(bad, bad=True)
        clean_violations, _ = check(clean)
        bad_violations, _ = check(bad)
    finally:
        shutil.rmtree(root, ignore_errors=True)
    ok = not clean_violations and len(bad_violations) == 4
    print("self-test: clean fixture -> {} violation(s); bad fixture -> {} violation(s)".format(len(clean_violations), len(bad_violations)))
    for v in clean_violations + bad_violations:
        print("  " + v)
    print("self-test " + ("passed" if ok else "FAILED"))
    return 0 if ok else 1


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument("--plugin-dir", action="append", dest="plugin_dirs",
                        help="plugin root; repeatable (default: Open3DPuppet)")
    parser.add_argument("--self-test", action="store_true", help="check the checker against generated fixtures")
    args = parser.parse_args(argv)

    violations = []
    try:
        if args.self_test:
            return self_test()
        for plugin_dir in args.plugin_dirs or DEFAULT_PLUGIN_DIRS:
            found, modules = check(os.path.abspath(plugin_dir))
            print("Checked modules of {}: {}".format(os.path.basename(os.path.abspath(plugin_dir)), ", ".join(modules)))
            violations.extend(found)
    except InputError as e:
        print("error: {}".format(e), file=sys.stderr)
        return 2

    if violations:
        for v in violations:
            print("::error::" + v)
        print("{} violation(s). Editor UI belongs in an Editor module (Open3DPuppetEditor), graph nodes in an UncookedOnly module (Open3DPuppetUncookedOnly) (ADR 0002, ADR 0014).".format(len(violations)))
        return 1
    print("OK: runtime, graph node and editor UI code are in their own modules.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
