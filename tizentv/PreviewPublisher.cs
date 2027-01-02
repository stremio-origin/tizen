using System;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Threading.Tasks;

namespace StremioOrigin
{
    // Samsung TV only. Resolve at runtime so a TV with no preview support can still start.
    internal static class PreviewPublisher
    {
        const string AssemblyName = "Tizen.TV.Service.ContentService";
        const string FrameworkPath = "/usr/share/dotnet.tizen/framework/" + AssemblyName + ".dll";
        const string PackageId = "StrOrigTV1";
        const int RetryDelayMs = 2000;
        [UnmanagedFunctionPointer(CallingConvention.Cdecl)]
        internal delegate void Write(string json);
        [UnmanagedFunctionPointer(CallingConvention.Cdecl)]
        internal delegate void Register(Write write);

        internal static readonly Write Callback = Queue;
        static readonly object Gate = new object();
        static string pending;
        static bool running;

        static void Queue(string json)
        {
            lock (Gate)
            {
                pending = json;
                if (running) return;
                running = true;
                Task.Run(Drain);
            }
        }

        // Serialize writes. A queued opt-out must supersede any pending card update.
        static async Task Drain()
        {
            while (true)
            {
                string json;
                lock (Gate)
                {
                    if (pending == null) { running = false; return; }
                    json = pending;
                    pending = null;
                }
                if (TryWrite(json)) continue;
                await Task.Delay(RetryDelayMs);
                lock (Gate) { if (pending != null) continue; }
                if (!TryWrite(json)) Console.Error.WriteLine("[preview] Samsung preview update failed");
            }
        }

        static bool TryWrite(string json)
        {
            try
            {
                Assembly assembly;
                try { assembly = Assembly.Load(new System.Reflection.AssemblyName(AssemblyName)); }
                catch { assembly = Assembly.LoadFrom(FrameworkPath); }
                var api = assembly.GetType(AssemblyName + ".ContentDBAPI");
                var set = api?.GetMethod("SetPreviewMetadata", new[] { typeof(string), typeof(string) });
                return true.Equals(set?.Invoke(null, new object[] { json, PackageId }));
            }
            catch (Exception) { return false; }
        }
    }
}
