namespace Pitaya.Logic
{
    public sealed class Counter : Behaviour
    {
        private int updates;

        public void Awake()
        {
            Pitaya.Core.Log.Info("Counter.Awake " + Pitaya.Time.delta);
        }

        public void OnEnable()
        {
            Pitaya.Core.Log.Info("Counter.OnEnable");
        }

        public void Start()
        {
            Pitaya.Core.Log.Info("Counter.Start");
        }

        public void Update()
        {
            if (updates >= 3)
                return;

            ++updates;
            Pitaya.Core.Log.Info("Counter.Update " + updates);
        }

        public void OnDisable()
        {
            Pitaya.Core.Log.Info("Counter.OnDisable");
        }

        public void OnDestroy()
        {
            Pitaya.Core.Log.Info("Counter.OnDestroy");
        }
    }
}
