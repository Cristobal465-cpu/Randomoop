using System;
using System.IO;
using System.Linq;
using System.Reflection;
using System.Runtime.InteropServices;

namespace DoorstopShim;

internal static class ChainloaderTrigger
{
    private const string LogPath = "/storage/emulated/0/Android/data/com.innersloth.spacemafia/files/doorstop_chainloader.log";

    private static void Log(string msg)
    {
        try { File.AppendAllText(LogPath, msg + "\n"); } catch { }
    }

    public static void Run()
    {
        try
        {
            try { File.Delete(LogPath); } catch { }
            Log("ChainloaderTrigger iniciado");

            Assembly bepInExAsm = AppDomain.CurrentDomain.GetAssemblies()
                .FirstOrDefault(a => a.GetName().Name == "BepInEx.Unity.IL2CPP");

            if (bepInExAsm == null)
            {
                Log("ERROR: No se encontro BepInEx.Unity.IL2CPP en memoria");
                return;
            }

            try
            {
                NativeLibrary.SetDllImportResolver(bepInExAsm, (libraryName, assembly, searchPath) =>
                {
                    if (libraryName == "starlight")
                    {
                        if (NativeLibrary.TryLoad("libstarlight.so", assembly, searchPath, out nint handle) ||
                            NativeLibrary.TryLoad("libstarlight.so", out handle))
                        {
                            Log("Resolver: libstarlight.so cargada OK");
                            return handle;
                        }
                        Log("Resolver: TryLoad(libstarlight.so) fallo");
                    }
                    return IntPtr.Zero;
                });
                Log("DllImportResolver registrado");
            }
            catch (InvalidOperationException)
            {
                Log("Aviso: Ya existia un DllImportResolver en BepInEx.Unity.IL2CPP");
            }

            Type interopMgr = bepInExAsm.GetType("BepInEx.Unity.IL2CPP.Il2CppInteropManager");
            MethodInfo preload = interopMgr?.GetMethod(
                "PreloadInteropAssemblies",
                BindingFlags.Public | BindingFlags.NonPublic | BindingFlags.Static);

            if (preload != null)
            {
                Log("Llamando a PreloadInteropAssemblies()...");
                preload.Invoke(null, null);
                Log("PreloadInteropAssemblies() OK");
            }
            else
            {
                Log("Aviso: No se encontro PreloadInteropAssemblies()");
            }

            Type chainloaderType = bepInExAsm.GetType("BepInEx.Unity.IL2CPP.IL2CPPChainloader");
            object instance = chainloaderType?
                .GetProperty("Instance", BindingFlags.Public | BindingFlags.Static)?
                .GetValue(null);

            if (instance == null)
            {
                Log("ERROR: IL2CPPChainloader.Instance es null");
                return;
            }

            MethodInfo execute = chainloaderType.GetMethod(
                "Execute",
                BindingFlags.Public | BindingFlags.Instance);

            if (execute == null)
            {
                Log("ERROR: No se encontro IL2CPPChainloader.Execute()");
                return;
            }

            Log("Llamando a IL2CPPChainloader.Execute()...");
            execute.Invoke(instance, null);
            Log("IL2CPPChainloader.Execute() finalizado OK");
        }
        catch (Exception ex)
        {
            Log("EXCEPCION:\n" + ex);
        }
    }
}
