using System;
using System.Collections.Generic;
using System.Reflection;
using AutomationTool;
using Gauntlet;
using UnrealGame;

const string Parameter = "CoverageStartupAllowanceSeconds";
const string Diagnostic =
    "Invalid CoverageStartupAllowanceSeconds; expected zero or one non-negative integer that keeps MaxDuration within Int32.";

MethodInfo Resolve = typeof(HorizonQuestDemoTest).GetMethod(
    "GetMaxDurationSeconds",
    BindingFlags.NonPublic | BindingFlags.Static,
    null,
    new[] { typeof(Params) },
    null) ?? throw new InvalidOperationException("GetMaxDurationSeconds seam not found.");

int Invoke(params string[] Values)
{
    return (int)(Resolve.Invoke(null, new object[] { new Params(Values) })
        ?? throw new InvalidOperationException("GetMaxDurationSeconds returned null."));
}

void ExpectValue(string Label, int Expected, params string[] Values)
{
    int Actual = Invoke(Values);
    if (Actual != Expected)
    {
        throw new InvalidOperationException($"{Label}: expected {Expected}, got {Actual}.");
    }
}

void ExpectInvalid(string Label, params string[] Values)
{
    try
    {
        _ = Invoke(Values);
    }
    catch (TargetInvocationException Ex) when (Ex.InnerException is AutomationException Inner)
    {
        if (Inner.Message != Diagnostic)
        {
            throw new InvalidOperationException($"{Label}: unexpected diagnostic: {Inner.Message}");
        }
        return;
    }

    throw new InvalidOperationException($"{Label}: expected AutomationException.");
}

string V(string Value) => $"{Parameter}={Value}";

Environment.SetEnvironmentVariable("KANOBUILD_GAUNTLET_TEST_TIMEOUT_SECONDS", null);
ExpectValue("absent", 300);
ExpectValue("zero", 300, V("0"));
ExpectValue("positive", 360, V("60"));
ExpectValue("maximum", int.MaxValue, V("2147483347"));
ExpectInvalid("negative", V("-1"));
ExpectInvalid("empty", V(""));
ExpectInvalid("malformed", V("abc"));
ExpectInvalid("checked overflow", V("2147483348"));
ExpectInvalid("parse overflow", V("2147483648"));
ExpectInvalid("duplicate", V("0"), V("60"));

Environment.SetEnvironmentVariable("KANOBUILD_GAUNTLET_TEST_TIMEOUT_SECONDS", "900");
ExpectValue("suite budget", 900);
ExpectValue("suite budget plus startup", 960, V("60"));
ExpectInvalid("suite budget checked overflow", V("2147482748"));

void ExpectConfiguration(string Label, string? BuildKind, string? Budget, int ExpectedDuration,
    int Clients, int Editors, int Servers, params string[] Values)
{
    Environment.SetEnvironmentVariable("KANOBUILD_GAUNTLET_BUILD_KIND", BuildKind);
    Environment.SetEnvironmentVariable("KANOBUILD_GAUNTLET_TEST_TIMEOUT_SECONDS", Budget);
    const string Filter = "Plugin.HorizonQuest.EligibilityDiagnostics";
    Environment.SetEnvironmentVariable("KANOBUILD_GAUNTLET_AUTOMATION_FILTER", Filter);
    UnrealTestContext Context = new UnrealTestContext(null,
        new Dictionary<UnrealTargetRole, UnrealTestRoleContext>(), new UnrealTestOptions());
    Context.TestParams = new Params(Values);
    using HorizonQuestDemoTest Node = new HorizonQuestDemoTest(Context);
    HorizonQuestDemoTestConfig Config = Node.GetConfiguration();
    if (Config.MaxDuration != ExpectedDuration ||
        Config.RoleCount(UnrealTargetRole.Client) != Clients ||
        Config.RoleCount(UnrealTargetRole.Editor) != Editors ||
        Config.RoleCount(UnrealTargetRole.Server) != Servers ||
        Config.RequiredRoles.Count != (Clients > 0 ? 1 : 0) + (Editors > 0 ? 1 : 0) + (Servers > 0 ? 1 : 0))
    {
        throw new InvalidOperationException($"{Label}: role selection or duration mismatch.");
    }
    if (Environment.GetEnvironmentVariable("KANOBUILD_GAUNTLET_AUTOMATION_FILTER") != Filter)
    {
        throw new InvalidOperationException($"{Label}: node changed the shared Automation filter.");
    }
}

ExpectConfiguration("default client", null, null, 300, 1, 0, 0);
ExpectConfiguration("empty kind client", "", null, 300, 1, 0, 0);
ExpectConfiguration("standalone client", "Standalone", "900", 900, 1, 0, 0);
ExpectConfiguration("standalone role overrides", "Standalone", "900", 960, 3, 0, 1,
    "numclients=3", "server", V("60"));
ExpectConfiguration("default zero-client semantics", null, null, 300, 1, 0, 1,
    "numclients=0", "server");
ExpectConfiguration("editor", "Editor", "300", 300, 0, 1, 0);
ExpectConfiguration("editor role overrides remain editor", "eDiToR", "300", 360, 0, 1, 0,
    "numclients=3", "server", V("60"));
ExpectConfiguration("editor suite budget plus startup", "Editor", "900", 960, 0, 1, 0, V("60"));
ExpectConfiguration("editor fallback budget", "Editor", null, 300, 0, 1, 0);

Environment.SetEnvironmentVariable("KANOBUILD_GAUNTLET_BUILD_KIND", null);
Environment.SetEnvironmentVariable("KANOBUILD_GAUNTLET_TEST_TIMEOUT_SECONDS", null);
Environment.SetEnvironmentVariable("KANOBUILD_GAUNTLET_AUTOMATION_FILTER", null);
Console.WriteLine("ok: HorizonQuest startup allowance and production node role contracts (9 role cases)");
