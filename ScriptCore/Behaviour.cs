namespace Pitaya
{
    public abstract class Behaviour
    {
        public Entity entity { get; private set; }
        public Transform transform => entity.transform;

        // The runtime binds the owner after construction and before Awake.
        internal void Bind(ulong id)
        {
            entity = new Entity(id);
        }
    }
}
