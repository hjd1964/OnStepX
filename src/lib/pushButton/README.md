# Button events and tone detection

[Button](PushButton.h) combines a configured digital input or analog comparison
with button state, elapsed-time queries, consumable events, and SHC tone
detection. Construct it with pin, input mode, and packed trigger. Repeated
`poll()` calls are required; this object does not allocate an OnTask callback.

`isDown()`/`isUp()` report state. `wasPressed()`, `wasDoublePressed()`, and
`wasClicked()` consume their event unless `peek` is true; `clearPress()` clears
press state. `timeDown()`/`timeUp()` return milliseconds. Double-press history is
separate from consuming the ordinary press event.

Analog comparisons use the shared 10-bit input scale and packed threshold/
hysteresis conventions. The implementation also supports analog range
comparison; inspect [PushButton.cpp](PushButton.cpp) for its trigger decoding.
This is a different state machine from [Sense](../sense/README.md); do not assume
its click/event behavior exists on axis limit inputs.

`hasTone()` detects the nominal 12.5 Hz SHC signal; `toneFreq()` returns Hz in
its supported 0.05-5000 Hz range or NaN. Poll cadence and input filtering affect
both event and tone detection. Verify contact bounce, short presses, and the
actual hand-controller waveform at the application's poll rate.
