using System;
using System.Collections.Generic;
using System.Runtime.InteropServices;
using System.Threading;
using Tizen.Applications;

namespace StremioOrigin
{
    // App controls may arrive before the native library is loaded, or on a different
    // thread to the GL callback. Only the latest selection needs to be delivered.
    internal sealed class TitleRequest
    {
        const string PayloadKey = "PAYLOAD";
        const int MaxRequestChars = 2048;

        [UnmanagedFunctionPointer(CallingConvention.Cdecl)]
        internal delegate void Send(string data);
        string pending;

        internal void Receive(AppControlReceivedEventArgs args)
        {
            try
            {
                var control = args.ReceivedAppControl;
                string data = control.Uri;
                if (String.IsNullOrEmpty(data))
                {
                    var extras = control.ExtraData;
                    if (extras.IsCollection(PayloadKey))
                    {
                        IEnumerable<string> values;
                        if (extras.TryGet(PayloadKey, out values))
                            foreach (var value in values) { data = value; break; }
                    }
                    else extras.TryGet(PayloadKey, out data);
                }
                if (!String.IsNullOrEmpty(data) && data.Length <= MaxRequestChars)
                    Interlocked.Exchange(ref pending, data);
            }
            catch (Exception) { /* A normal launch may have no extra data. */ }
        }

        internal void Deliver(Send send)
        {
            if (send == null || Volatile.Read(ref pending) == null) return;
            var data = Interlocked.Exchange(ref pending, null);
            if (data != null) send(data);
        }
    }
}
