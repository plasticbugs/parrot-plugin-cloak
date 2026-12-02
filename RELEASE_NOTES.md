Changes since 0.1.6:

- Your MAME set can go anywhere on the card now. With cart firmware 1.11 or later, the cart looks for `/ARCADE/cloak.zip`, and if it isn't there it asks you to pick the set once and remembers where it is. With older firmware it looks only in `/ARCADE`, `/CLOAK` and `/CLOAK.ZIP`.
- High scores are now saved as `cloak.nv` next to the set. While the set stays in `/CLOAK`, that's the same file as the old `/CLOAK/CLOAK.NV`. If you move the set, move that file with it as `cloak.nv`.
- More USB pads work: Xbox 360, Xbox One and Series pads, and the Logitech F310 in either mode. Pads that showed up but never sent their buttons work now too. The Xbox pad support is ported from OGX-Mini (MIT).
- Fixes the full-screen flashes and most of the stray lines on consoles without the Super Game Module.

Source: https://github.com/plasticbugs/parrot-plugin-cloak/tree/v0.1.9
