# Board-Games

A collection of board games with a Qt WebEngine GUI.

## Qt GUI

The `BoardGamesGui` target loads `gui/index.html` and connects its controls to the C++ board implementations through `GuiController` and QWebChannel. Build it with Qt 6 components Core, Gui, Widgets, WebEngineWidgets, and WebChannel installed and discoverable by CMake. The standalone HTML page remains playable in a browser using its JavaScript fallback; C++ game logic is used when launched through the Qt target.
