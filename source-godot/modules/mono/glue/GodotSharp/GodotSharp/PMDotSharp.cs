// PMDotSharp — PMDoT Engine C# Namespace & NativeAOT-Ready ABI Layer (PMDT Studios)
// Provides modern `using PMDoT;` ergonomics while preserving `using Godot;` compatibility.

using System;
using System.Runtime.InteropServices;

#pragma warning disable CS1591

namespace PMDoT
{
    /// <summary>
    /// PMDoT Engine runtime metadata and C++20-compatible FNV-1a hashing helpers.
    /// </summary>
    public static class PMEngine
    {
        public const string BrandName = "PMDoT Engine";
        public const string StudioName = "PMDT Studios";
        public const uint AbiVersion = 0x00010000u;

        /// <summary>
        /// Zero-allocation UTF-8 FNV-1a 32-bit hash matching C++20 `pmdot::fnv1a_32`.
        /// </summary>
        public static uint HashName(ReadOnlySpan<char> name)
        {
            uint hash = 2166136261u;
            Span<byte> utf8Buf = stackalloc byte[4];
            for (int i = 0; i < name.Length; i++)
            {
                char c = name[i];
                if (c < 0x80)
                {
                    hash ^= (byte)c;
                    hash *= 16777619u;
                }
                else
                {
                    int written = System.Text.Encoding.UTF8.GetBytes(name.Slice(i, 1), utf8Buf);
                    for (int b = 0; b < written; b++)
                    {
                        hash ^= utf8Buf[b];
                        hash *= 16777619u;
                    }
                }
            }
            return hash;
        }
    }

    /// <summary>
    /// Blittable flat ABI table matching `PMDoTAbiTable` in `modules/mono/pm_native_abi.h`.
    /// </summary>
    [StructLayout(LayoutKind.Sequential)]
    public struct PMDotAbiTable
    {
        public uint AbiVersion;
        public uint StructSize;
        public IntPtr HashNameFn;
        public IntPtr ClassExistsFn;
        public IntPtr GetRegisteredClassCountFn;
    }

    // Ergonomic PMDoT base aliases preserving full binary compatibility with GodotSharp types.
    public partial class PMObject : Godot.GodotObject { }
    public partial class PMNode : Godot.Node { }
    public partial class PMNode2D : Godot.Node2D { }
    public partial class PMNode3D : Godot.Node3D { }
    public partial class PMControl : Godot.Control { }
}
