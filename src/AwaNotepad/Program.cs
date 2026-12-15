using System;
using AwAUI;
using AwAUI.Desktop;
using AwAUI.Themes.Fluent;
using AwAUI.UI;
using AwaNotepad.Services;

namespace AwaNotepad;

public static class Program
{
    public static int Main(string[] args)
    {
        AppServices.Initialize(args);

        return AwAppBuilder.Create()
            .UsePlatformDetect()
            .UseGpuRenderer(!AppServices.StartSoftware)
            .UseDefaultTextEngine()
            .UseWindow(options =>
            {
                options.Title = "AwaNotepad";
                options.Size = new Size(1120, 760);
                options.MinWidth = 520;
                options.MinHeight = 360;
            })
            .ConfigureHost(host =>
            {
                host.UseFluentTheme();
            })
            .Run(new MainPage());
    }
}
