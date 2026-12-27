using System;
using System.Runtime.CompilerServices;

namespace Pitaya
{
    /// <summary>Access the owning game object from main-thread script callbacks.</summary>
    public sealed class GameObject
    {
        internal GameObject(Entity owner)
        {
            entity = owner;
        }

        public Entity entity { get; }
        public Transform transform => entity.transform;
        public bool isValid => entity.isValid;

        public string name
        {
            get => entity.name;
            set
            {
                if (value == null)
                    throw new ArgumentNullException(nameof(value));

                WriteName(entity.id, value).ThrowIfFailed("GameObject.name");
            }
        }

        public bool activeSelf
        {
            get
            {
                ReadActiveSelf(entity.id, out int active).ThrowIfFailed("GameObject.activeSelf");
                return active != 0;
            }
        }

        /// <summary>Effective state after the last scene hierarchy update.</summary>
        public bool activeInHierarchy
        {
            get
            {
                ReadActiveInHierarchy(entity.id, out int active).ThrowIfFailed("GameObject.activeInHierarchy");
                return active != 0;
            }
        }

        public void SetActive(bool active)
        {
            WriteActive(entity.id, active ? 1 : 0).ThrowIfFailed("GameObject.SetActive");
        }

        [MethodImpl(MethodImplOptions.InternalCall)]
        private static extern BindingResult WriteName(ulong id, string value);

        [MethodImpl(MethodImplOptions.InternalCall)]
        private static extern BindingResult ReadActiveSelf(ulong id, out int active);

        [MethodImpl(MethodImplOptions.InternalCall)]
        private static extern BindingResult ReadActiveInHierarchy(ulong id, out int active);

        [MethodImpl(MethodImplOptions.InternalCall)]
        private static extern BindingResult WriteActive(ulong id, int active);
    }
}
