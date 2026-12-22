# Plugin Class

The `Plugin` class serves as a base class for creating plugins that hook into various system events.  
To use it, inherit from `Plugin` and override the necessary virtual methods.  
Examples of plugin usage can be found in the `examples/plugins` folder.
Place your new class in the `src/plugins/<MyPlugin>` directory
---

## Public Methods

### Constructor
`Plugin();`  
Initializes the plugin when an instance is created.

---

### Destructor
`virtual ~Plugin();`  
Cleans up resources when the plugin is destroyed.

---

## Virtual Methods (Override in derived classes)

### `on_setup()`
- **Description:** Called at the beginning of the sketch setup process.  
- **Location:** `setup()`, `H-Radio-Mini.ino`.

### `on_end_setup()`
- **Description:** Called at the end of the sketch setup process.  
- **Location:** `setup()`, `H-Radio-Mini.ino`.

### `on_connect()`
- **Description:** Triggered after a successful network connection.  
- **Location:** `MyNetwork::begin()`, `H-Radio-Mini/src/core/network.cpp`.

### `on_start_play()`
- **Description:** Triggered when playback starts.  
- **Location:**  
  - `Player::_play(uint16_t stationId)`, `H-Radio-Mini/src/core/player.cpp`.  
  - `Player::browseUrl()`, `H-Radio-Mini/src/core/player.cpp`.

### `on_stop_play()`
- **Description:** Triggered when playback stops.  
- **Location:** `Player::_stop(bool alreadyStopped)`, `H-Radio-Mini/src/core/player.cpp`.

### `on_track_change()`
- **Description:** Triggered when the current track changes.  
- **Location:** `Display::_title()`, `H-Radio-Mini/src/core/display.cpp`.

### `on_station_change()`
- **Description:** Triggered when the current station changes.  
- **Location:** `Player::loop()`, `H-Radio-Mini/src/core/player.cpp`.

### `on_display_queue(requestParams_t &request, bool &result)`
- **Description:** Triggered when a command is dequeued for the display.  
- **Parameters:**  
  - `request`: Reference to a `requestParams_t` structure (defined in `H-Radio-Mini/src/core/common.h`).  
  - `result`: Set to `false` to stop queue processing or `true` to continue.  
- **Location:** `Display::loop()`, `H-Radio-Mini/src/core/display.cpp`.

### `on_display_player()`
- **Description:** Triggered when the player UI is displayed.  
- **Location:**  
  - `Display::_start()`, `display.cpp`.  
  - `Display::_swichMode(displayMode_e newmode)`, `H-Radio-Mini/src/core/display.cpp`.

### `on_ticker()`
- **Description:** Triggered once every second.  
- **Location:** `ticks()`, `H-Radio-Mini/src/core/network.cpp`.

### `on_btn_click(controlEvt_e &btnid)`
- **Description:** Triggered when a button is clicked.  
- **Parameters:**  
  - `btnid`: Reference to the button ID (defined in `H-Radio-Mini/src/core/common.h`).  
- **Location:** `onBtnClick(int id)`, `H-Radio-Mini/src/core/controls.cpp`.

---

## Protected Methods

### `registerPlugin()`
- **Description:** Registers the plugin with the plugin manager.

