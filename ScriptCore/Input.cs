using System;
using System.Runtime.InteropServices;

namespace Pitaya
{
    public static class Input
    {
        private static readonly byte[] keyStates = new byte[(int)KeyCode.Invalid];

        private static void Synchronize(IntPtr source, int count)
        {
            if (count != keyStates.Length)
                throw new InvalidOperationException("KeyCode count differs from the engine. Rebuild Pitaya.ScriptCore.dll.");

            Marshal.Copy(source, keyStates, 0, count);
        }

        // Bit 0 is the current sample and bit 1 is the previous sample.
        private static byte GetState(KeyCode key)
        {
            uint index = (uint)key;
            return index < keyStates.Length ? keyStates[index] : (byte)0;
        }

        /// <summary>True while the key or mouse button is held.</summary>
        public static bool GetKeyDown(KeyCode key) => (GetState(key) & 1) != 0;

        /// <summary>True on the frame the key or mouse button was pressed.</summary>
        public static bool GetKeyPressed(KeyCode key) => GetState(key) == 1;

        /// <summary>True on the frame the key or mouse button was released.</summary>
        public static bool GetKeyReleased(KeyCode key) => GetState(key) == 2;
    }
}
