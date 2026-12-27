namespace Pitaya
{
    public static class Time
    {
        private static float cachedDelta;
        private static float cachedFixedDelta;

        /// <summary>Elapsed game time in seconds for the current frame.</summary>
        public static float delta
        {
            get { return cachedDelta; }
        }

        /// <summary>Time in seconds per fixed simulation step.</summary>
        public static float fixedDelta
        {
            get { return cachedFixedDelta; }
        }

        private static void Synchronize(float delta, float fixedDelta)
        {
            cachedDelta = delta;
            cachedFixedDelta = fixedDelta;
        }
    }
}
