using System;

namespace Pitaya
{
    // Matches VirtualMachine::ScriptBindings::Result.
    internal enum BindingResult
    {
        Success,
        Unavailable,
    }

    internal static class BindingResultExtensions
    {
        internal static void ThrowIfFailed(this BindingResult result, string member)
        {
            if (result != BindingResult.Success)
                throw new InvalidOperationException(member + " is unavailable.");
        }
    }
}
