namespace Pitaya
{
    public abstract class Behaviour
    {
        public GameObject gameObject { get; private set; }
        public Entity entity { get; private set; }
        public Transform transform => entity.transform;

        // The runtime binds the owner after construction and before Awake.
        private void Bind(ulong id)
        {
            entity = new Entity(id);
            gameObject = new GameObject(entity);
        }
    }
}
