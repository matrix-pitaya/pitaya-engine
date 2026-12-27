using System.Runtime.CompilerServices;

namespace Pitaya
{
    /// <summary>Access the live scene only from main-thread script callbacks.</summary>
    public readonly struct Entity
    {
        internal readonly ulong id;

        internal Entity(ulong id)
        {
            this.id = id;
            transform = new Transform(id);
        }

        public Transform transform { get; }
        public bool isValid => CheckEntity(id) == BindingResult.Success;
        public string name
        {
            get
            {
                string value = ReadName(id, out BindingResult result);
                result.ThrowIfFailed("Entity.name");
                return value;
            }
        }

        [MethodImpl(MethodImplOptions.InternalCall)]
        private static extern BindingResult CheckEntity(ulong id);

        [MethodImpl(MethodImplOptions.InternalCall)]
        private static extern string ReadName(ulong id, out BindingResult result);
    }
}
