// Copyright 1998-2019 Epic Games, Inc. All Rights Reserved.

using System;
using System.Collections.Generic;
using System.Globalization;
using System.Linq;
using System.Text;
using System.Threading.Tasks;
using AutomationTool;
using Gauntlet;
using System.IO;
using System.IO.Compression;

namespace UnrealGame
{

	public class HorizonQuestDemoTestConfig : UnrealTestConfiguration
	{
		/// <summary>
		/// Map to use
		/// </summary>

		
		[AutoParam]
		public string AdditionalCommandLine = "";

        /// <summary>
        /// Applies these options to the provided app config
        /// </summary>
        /// <param name="AppConfig"></param>
        public override void ApplyToConfig(UnrealAppConfig AppConfig, UnrealSessionRole ConfigRole, IEnumerable<UnrealSessionRole> OtherRoles)
		{
			base.ApplyToConfig(AppConfig, ConfigRole, OtherRoles);

			AppConfig.CommandLine += " -FORCELOGFLUSH";
			AppConfig.CommandLine += " " + AdditionalCommandLine;
			
	
		}
	}
	public class HorizonQuestDemoTest : UnrealTestNode<HorizonQuestDemoTestConfig>
	{
		private const string CoverageStartupAllowanceParameter = "CoverageStartupAllowanceSeconds";
		private const string InvalidCoverageStartupAllowanceMessage =
			"Invalid CoverageStartupAllowanceSeconds; expected zero or one non-negative integer that keeps MaxDuration within Int32.";

		public HorizonQuestDemoTest(UnrealTestContext InContext) : base(InContext)
		{
		}

		private static int GetAutomationBudgetSeconds()
		{
			string RawTimeout = Environment.GetEnvironmentVariable("KANOBUILD_GAUNTLET_TEST_TIMEOUT_SECONDS");
			if (string.IsNullOrEmpty(RawTimeout))
			{
				// The CI lane documents a 900-second automation budget. The previous 300-second
				// default was below a cold Editor start (Jenkins Build/Development #130 measured
				// 278 seconds of editor startup before the first test could run), so the Editor
				// role timed out before executing any case and published no JUnit payload.
				return 900;
			}
			if (!int.TryParse(RawTimeout, NumberStyles.None, CultureInfo.InvariantCulture, out int TimeoutSeconds) ||
				TimeoutSeconds < 1 || TimeoutSeconds > 3600)
			{
				throw new AutomationException("Invalid Gauntlet suite timeout; expected an integer from 1 to 3600 seconds.");
			}
			return TimeoutSeconds;
		}

		private static int GetMaxDurationSeconds(Params TestParams)
		{
			List<string> RawAllowances = TestParams.ParseValues(CoverageStartupAllowanceParameter);
			if (RawAllowances.Count > 1)
			{
				throw new AutomationException(InvalidCoverageStartupAllowanceMessage);
			}

			string RawAllowance = RawAllowances.Count == 0 ? "0" : RawAllowances[0];
			if (!int.TryParse(RawAllowance, NumberStyles.AllowLeadingSign, CultureInfo.InvariantCulture, out int StartupAllowanceSeconds) ||
				StartupAllowanceSeconds < 0)
			{
				throw new AutomationException(InvalidCoverageStartupAllowanceMessage);
			}

			try
			{
				return checked(GetAutomationBudgetSeconds() + StartupAllowanceSeconds);
			}
			catch (OverflowException)
			{
				throw new AutomationException(InvalidCoverageStartupAllowanceMessage);
			}
		}

		public override HorizonQuestDemoTestConfig GetConfiguration()
		{
			HorizonQuestDemoTestConfig Config = base.GetConfiguration();
			Config.MaxDuration = GetMaxDurationSeconds(Context.TestParams);
			if (string.Equals(Environment.GetEnvironmentVariable("KANOBUILD_GAUNTLET_BUILD_KIND"),
				"Editor", StringComparison.OrdinalIgnoreCase))
			{
				Config.RequireRole(UnrealTargetRole.Editor);
				return Config;
			}

			int ClientCount = Context.TestParams.ParseValue("numclients", 1);
			bool WithServer = Context.TestParams.ParseParam("server");

			if (ClientCount > 0)
			{
				Config.RequireRoles(UnrealTargetRole.Client, ClientCount);
			}

			if (WithServer)
			{
				Config.RequireRoles(UnrealTargetRole.Server, 1);
			}

			UnrealTestRole ClientRole = Config.RequireRole(UnrealTargetRole.Client);

			//ClientRole.Controllers.Add("HorizonQuestDemo");
			return Config;
		}

	}

}
