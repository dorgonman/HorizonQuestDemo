using System;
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

Console.WriteLine("ok: HorizonQuest startup allowance behavior contract");
