using System;
using System.IO;
using System.Runtime.InteropServices;
using AwAUI;
using AwAUI.Desktop;
using AwAUI.Platform;
using AwAUI.Themes.Fluent;
using AwAUI.UI;
using AwaNotepad.Services;

namespace AwaNotepad;

public static partial class Program
{
    private const uint CoInitApartmentThreaded = 0x2;

    [LibraryImport("ole32.dll", EntryPoint = "CoInitializeEx")]
    private static partial int CoInitializeEx(nint pvReserved, uint coInit);

    [STAThread]
    public static int Main(string[] args)
    {
        // The UI thread must be an STA apartment: AwAUI's Win32 storage provider calls
        // SHBrowseForFolderW with BIF_NEWDIALOGSTYLE synchronously, which deadlocks on an MTA thread.
        try
        {
            CoInitializeEx(IntPtr.Zero, CoInitApartmentThreaded);
        }
        catch
        {
            // COM initialization failure is non-fatal for the rest of the app.
        }

        bool shellFlag = false;
        bool hasDocumentArgument = false;
        foreach (string arg in args)
        {
            if (string.Equals(arg, "--install-shell", StringComparison.OrdinalIgnoreCase))
            {
                ShellIntegration.SetFileMenu(true);
                ShellIntegration.SetFolderMenu(true);
                shellFlag = true;
            }
            else if (string.Equals(arg, "--uninstall-shell", StringComparison.OrdinalIgnoreCase))
            {
                ShellIntegration.SetFileMenu(false);
                ShellIntegration.SetFolderMenu(false);
                shellFlag = true;
            }
            else if (!arg.StartsWith("-", StringComparison.Ordinal) && (File.Exists(arg) || Directory.Exists(arg)))
            {
                hasDocumentArgument = true;
            }
        }
        if (shellFlag && !hasDocumentArgument)
        {
            return 0;
        }

        AppServices.Initialize(args);

        // Register Arc styles/controls and syntax themes before the host starts so the code editor
        // has its language grammars and token colours ready on first paint.
        AwA.Arc.ArcControls.Register();
        AwA.Arc.ArcEditorControls.Register();
        AwA.Arc.ArcTheme.Register();

        return AwAppBuilder.Create()
            .UsePlatformDetect()
            .UseGpuRenderer(!AppServices.StartSoftware)
            .UseDefaultTextEngine()
            .ConfigureHost(host =>
            {
                host.UseFluentTheme();
            })
            .RunApplication(new AwaNotepadApplication(), args);
    }
}

/// <summary>
/// Creates the main window explicitly so all WindowOptions (including the application icon)
/// reach the platform window; AwAppBuilder.Run(Node) only forwards a subset of options.
/// </summary>
public sealed class AwaNotepadApplication : Application
{
    public override void Initialize()
    {
        base.Initialize();
    }

    public override void OnFrameworkInitializationCompleted()
    {
        if (Lifetime is DesktopApplicationLifetime desktop)
        {
            desktop.MainWindow = new Window(new WindowOptions
            {
                Title = "AwaNotepad",
                Size = new Size(1120, 760),
                MinWidth = 520,
                MinHeight = 360,
                Icon = AppIcon.Load(),
            })
            {
                Content = new MainPage(),
            };
        }
    }
}
