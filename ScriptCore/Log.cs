using System.Runtime.CompilerServices;

namespace Pitaya.Core
{
    public static class Log
    {
        [MethodImpl(MethodImplOptions.InternalCall)]
        public static extern void Info(string message);

        [MethodImpl(MethodImplOptions.InternalCall)]
        public static extern void Warning(string message);

        [MethodImpl(MethodImplOptions.InternalCall)]
        public static extern void Debug(string message);

        [MethodImpl(MethodImplOptions.InternalCall)]
        public static extern void Error(string message);
    }
}
