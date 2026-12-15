using System;
using System.IO;
using System.Runtime.InteropServices;
using System.Security;
using Microsoft.Win32;

namespace AwaNotepad.Services;

/// <summary>
/// Registers/unregisters AwaNotepad in Windows Explorer's file and folder context menus
/// (per-user HKCU\Software\Classes, no administrator rights required).
/// </summary>
public static partial class ShellIntegration
{
    private const string MenuKeyName = "AwaNotepad";
    private const string FileShellKey = @"Software\Classes\*\shell\" + MenuKeyName;
    private const string DirectoryShellKey = @"Software\Classes\Directory\shell\" + MenuKeyName;
    private const string DirectoryBackgroundKey = @"Software\Classes\Directory\Background\shell\" + MenuKeyName;

    internal static string? ExecutablePathOverrideForTests { get; set; }

    private const int ShcneAssocChanged = 0x08000000;
    private const uint ShcnfIdList = 0x0000;

    [LibraryImport("shell32.dll", EntryPoint = "SHChangeNotify")]
    private static partial void SHChangeNotify(int wEventId, uint uFlags, nint dwItem1, nint dwItem2);

    private static void NotifyShell()
    {
        try
        {
            SHChangeNotify(ShcneAssocChanged, ShcnfIdList, IntPtr.Zero, IntPtr.Zero);
        }
        catch
        {
            // Explorer still picks up registry changes without an explicit notification.
        }
    }

    public static string ExecutablePath
    {
        get
        {
            if (!string.IsNullOrWhiteSpace(ExecutablePathOverrideForTests))
            {
                return ExecutablePathOverrideForTests!;
            }
            string? process = Environment.ProcessPath;
            if (!string.IsNullOrWhiteSpace(process) &&
                process.EndsWith(".exe", StringComparison.OrdinalIgnoreCase) &&
                File.Exists(process))
            {
                return process;
            }
            return Path.Combine(AppContext.BaseDirectory, "AwaNotepad.exe");
        }
    }

    public static bool IsFileMenuInstalled()
    {
        try
        {
            using RegistryKey? key = Registry.CurrentUser.OpenSubKey(FileShellKey);
            using RegistryKey? cmd = key?.OpenSubKey("command");
            return cmd?.GetValue(string.Empty) is string value && value.Length > 0;
        }
        catch
        {
            return false;
        }
    }

    public static bool IsFolderMenuInstalled()
    {
        try
        {
            return HasCommand(DirectoryShellKey) || HasCommand(DirectoryBackgroundKey);
        }
        catch
        {
            return false;
        }
    }

    private static bool HasCommand(string keyPath)
    {
        using RegistryKey? key = Registry.CurrentUser.OpenSubKey(keyPath);
        using RegistryKey? cmd = key?.OpenSubKey("command");
        return cmd?.GetValue(string.Empty) is string value && value.Length > 0;
    }

    public static void SetFileMenu(bool enabled)
    {
        if (enabled)
        {
            Register(FileShellKey, MenuLabel("file"), "%1");
        }
        else
        {
            Delete(FileShellKey);
        }
        NotifyShell();
    }

    public static void SetFolderMenu(bool enabled)
    {
        if (enabled)
        {
            Register(DirectoryShellKey, MenuLabel("folder"), "%1");
            Register(DirectoryBackgroundKey, MenuLabel("folder"), "%V");
        }
        else
        {
            Delete(DirectoryShellKey);
            Delete(DirectoryBackgroundKey);
        }
        NotifyShell();
    }

    internal static string MenuLabel(string kind)
    {
        bool zh = Localization.CurrentLanguage == UiLanguage.ZhCn;
        if (zh)
        {
            return kind == "file" ? "用 AwaNotepad 打开(&A)" : "用 AwaNotepad 打开文件夹(&A)";
        }
        return kind == "file" ? "Open with AwaNotepad" : "Open Folder with AwaNotepad";
    }

    internal static string BuildCommandValue(string exePath, string argumentToken)
    {
        return "\"" + exePath + "\" \"" + argumentToken + "\"";
    }

    internal static string BuildIconValue(string exePath)
    {
        return "\"" + exePath + "\",0";
    }

    private static void Register(string keyPath, string label, string argToken)
    {
        string exe = ExecutablePath;
        using RegistryKey key = Registry.CurrentUser.CreateSubKey(keyPath, writable: true);
        key.SetValue(string.Empty, label, RegistryValueKind.String);
        key.SetValue("Icon", BuildIconValue(exe), RegistryValueKind.String);
        using RegistryKey command = key.CreateSubKey("command", writable: true);
        command.SetValue(string.Empty, BuildCommandValue(exe, argToken), RegistryValueKind.String);
    }

    private static void Delete(string keyPath)
    {
        try
        {
            Registry.CurrentUser.DeleteSubKeyTree(keyPath, throwOnMissingSubKey: false);
        }
        catch (SecurityException)
        {
            throw;
        }
        catch (UnauthorizedAccessException)
        {
            throw;
        }
    }
}
