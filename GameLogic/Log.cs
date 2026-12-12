using System.Runtime.CompilerServices;

namespace Pitaya.Core
{
    internal static class Log
    {
        [MethodImpl(MethodImplOptions.InternalCall)]
        internal static extern void Info(string message);
    }
}
