// Copyright 2026 Lifelike & Believable. All Rights Reserved.

// The Puppet Solve graph node is in an UncookedOnly module (ADR 0014), and animation Blueprints saved
// when it was in Open3DPuppetEditor still find it.

#include "PuppetTestHarness.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "UObject/Class.h"
#include "UObject/CoreRedirects.h"
#include "UObject/Package.h"
#include "UObject/UObjectGlobals.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPuppetGraphNodeUncookedOnlyTest, "Open3DPuppet.Editor.GraphNode.IsUncookedOnly", OPEN3DPUPPET_TEST_FLAGS)
bool FPuppetGraphNodeUncookedOnlyTest::RunTest(const FString& Parameters)
{
	const UClass* Node = FindObject<UClass>(nullptr, TEXT("/Script/Open3DPuppetUncookedOnly.AnimGraphNode_PuppetSolve"));
	if (!TestNotNull(TEXT("The Puppet Solve node is in Open3DPuppetUncookedOnly"), Node))
	{
		return false;
	}
	// The Blueprint compiler warns about a graph node whose package is EditorOnly and not UncookedOnly
	// (UE 5.8.4, BlueprintEditorUtils.cpp, ValidateEditorOnlyNodes).
	TestTrue(TEXT("Its package is UncookedOnly"), Node->GetOutermost()->HasAnyPackageFlags(PKG_UncookedOnly));
	TestFalse(TEXT("Its package is not EditorOnly"), Node->GetOutermost()->HasAnyPackageFlags(PKG_EditorOnly));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPuppetGraphNodeRedirectTest, "Open3DPuppet.Editor.GraphNode.OldModulePathRedirects", OPEN3DPUPPET_TEST_FLAGS)
bool FPuppetGraphNodeRedirectTest::RunTest(const FString& Parameters)
{
	const FCoreRedirectObjectName Old(FString(TEXT("/Script/Open3DPuppetEditor.AnimGraphNode_PuppetSolve")));
	TestEqual(TEXT("The node's old path leads to the new one"),
		FCoreRedirects::GetRedirectedName(ECoreRedirectFlags::Type_Class, Old).ToString(),
		FString(TEXT("/Script/Open3DPuppetUncookedOnly.AnimGraphNode_PuppetSolve")));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
