# aerospace-swipe advanced config

aerospace-swipe now supports both preset sensitivity levels and low-level tuning knobs.
the menu bar controls write to `~/.config/aerospace-swipe/config.json`, and manual edits can be applied with `Reload Saved Settings` from the menu or by restarting the launch agent.

## preset controls

### `sensitivity` · *int* · default **2**

swipe sensitivity preset:

- `1`: low sensitivity, requires a longer swipe
- `2`: medium sensitivity
- `3`: high sensitivity, shortest swipe distance

this preset fills in `distance_pct`, `min_travel`, `fast_distance_factor`, and `fast_velocity_threshold`.
if you also set those low-level keys explicitly, the explicit values win.

### `show_menu_bar` · *bool* · default **true**

shows the menu bar icon and runtime controls.

## core toggles

### `natural_swipe` · *bool* · default **false**

reverses logical direction so a physical swipe right moves forward instead of back.

### `wrap_around` · *bool* · default **true**

allows cycling from the last workspace directly to the first and vice versa.

### `haptic` · *bool* · default **false**

triggers a short haptic pulse after every successful workspace switch.

### `skip_empty` · *bool* · default **true**

when true, empty workspaces are removed from the cycling order.

### `fingers` · *int* · default **3**

exact finger count required for a gesture to register.

## tuning knobs

### `swipe_tolerance` · *int* · default **2**

how many fingers may briefly lag or move the wrong way before the gesture is cancelled.

### `distance_pct` · *float* · default **0.20**

distance required for a standard swipe when `sensitivity = 2`.

### `velocity_pct` · *float* · default **0.10**

arming threshold used to classify a swipe as fast.

### `settle_factor` · *float* · default **0.25**

reserved settling factor for swipe classification.

### `min_step` · *float* · default **0.006**

minimum per-frame horizontal movement each finger must keep while a slow gesture is tracked.

### `min_travel` · *float* · default **0.035**

aggregate travel required to transition from idle to armed when `sensitivity = 2`.

### `min_step_fast` · *float* · default **0.0**

reduced per-frame requirement that applies only when the swipe is already classified as fast.

### `min_travel_fast` · *float* · default **0.003**

smaller distance threshold to arm a fast swipe.

### `fast_distance_factor` · *float* · default **0.60**

fast swipes may trigger after reaching this fraction of `distance_pct`.

### `fast_velocity_threshold` · *float* · default **0.35**

minimum velocity required for fast early triggering when `sensitivity = 2`.

### `palm_disp` · *float* · default **0.025**

reserved palm rejection displacement threshold.

### `palm_age` · *float* · default **0.06**

reserved palm rejection timing threshold.

### `palm_velocity` · *float* · default **0.1**

reserved palm rejection velocity threshold.
