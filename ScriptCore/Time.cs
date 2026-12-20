using System.Runtime.CompilerServices;

namespace Pitaya
{
    public static class Time
    {
        /// <summary>Read on the main thread before starting background work.</summary>
        public static float delta => GetDelta();
        public static float fixedDelta => GetFixedDelta();

        /// <summary>Returns the current frame delta. Main thread only.</summary>
        [MethodImpl(MethodImplOptions.InternalCall)]
        public static extern float GetDelta();

        [MethodImpl(MethodImplOptions.InternalCall)]
        public static extern float GetFixedDelta();
    }
}
