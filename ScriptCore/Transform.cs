using System.Runtime.CompilerServices;

namespace Pitaya
{
    public sealed class Transform
    {
        private readonly ulong id;

        internal Transform(ulong id)
        {
            this.id = id;
        }

        /// <summary>Read or write the entity's local position on the main thread.</summary>
        public Vector3 localPosition
        {
            get
            {
                ReadLocalPosition(id, out Vector3 position).ThrowIfFailed("Transform.localPosition");
                return position;
            }
            set
            {
                WriteLocalPosition(id, ref value).ThrowIfFailed("Transform.localPosition");
            }
        }

        [MethodImpl(MethodImplOptions.InternalCall)]
        private static extern BindingResult ReadLocalPosition(ulong id, out Vector3 position);

        [MethodImpl(MethodImplOptions.InternalCall)]
        private static extern BindingResult WriteLocalPosition(ulong id, ref Vector3 position);
    }
}
