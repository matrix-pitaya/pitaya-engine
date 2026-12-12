using System.Runtime.CompilerServices;

namespace Pitaya
{
    public static class Time
    {
        public static float delta => GetDelta();
        public static float fixedDelta => GetFixedDelta();

        [MethodImpl(MethodImplOptions.InternalCall)]
        public static extern float GetDelta();

        [MethodImpl(MethodImplOptions.InternalCall)]
        public static extern float GetFixedDelta();
    }
}
