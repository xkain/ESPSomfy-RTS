---
fr_source: 4d599d02a241
---

# Repeat a remote

This window adds a remote to the list of those ESPSomfy-RTS retransmits, for a motor that picks it
up poorly. It opens from the [Repeater](index.md#repeater) tab of the Radio page, with the
**Capture a remote to repeat** card.

![Repeat a remote window](v3/img/radio-fen-repeteur){ .on-glb }

On the left (at the top on a phone), the window reminds you of the number of **Repeated remotes**
out of 7 and the warning: only if the motor picks up poorly a remote that ESPSomfy-RTS hears well,
and never the same one on two controllers, or there will be an echo. If the list is already
full, the window does not open: *The repeater list is full.*

## Listening { #listen }

Listening starts as soon as the window opens and lasts **30 seconds**: *Press a button on the
remote*. Any button, near the controller; the link is made at the first frame. `Close` stops
listening.

## The result { #result }

![Repeat a remote window, repeater assigned](v3/img/radio-fen-repeteur-resultat){ .on-glb }

| Result | What the window shows | What to do |
|---|---|---|
| **Repeater assigned** | the remote's protocol, number of bits, address and signal: *The signals of this remote are now repeated.* | `Close`, or `Repeat another` |
| *This remote is already repeated.* | the same information | `Listen to another` starts listening again |
| *No remote heard* | *Check its battery or move closer to the controller, then try again.* | `Retry` |

The added remote shows up right away in the Repeater tab, where you can give it a name or stop
repeating it. Nothing else to save: repeating starts right away.

See also the [One remote, a single repeating controller](index.md#repeater) warning.
