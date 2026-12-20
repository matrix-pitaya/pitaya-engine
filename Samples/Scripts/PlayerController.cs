using Pitaya.Core;

namespace Pitaya.Logic
{
    public sealed class PlayerController : Behaviour
    {
        public float speed = 5.0f;

        public void Start()
        {
            Log.Info(entity.name);
        }

        public void Update()
        {
            transform.localPosition += Vector3.right * speed * Time.delta;
        }
    }
}
