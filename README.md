# Zyphryon UI

Build a retained game interface in C++ or JSON. A `.ui` file describes the widgets, a `.theme` file styles them,
and a `Model` supplies live values. You can mix markup and C++ in the same tree.

[Setup](#setup) · [Layouts](#layouts) · [Bindings](#bindings) · [Themes](#themes) · [Bar fills](#bar-fills) ·
[Lists](#lists) · [Input](#input) · [Editors](#editor-widgets) · [Drawing](#drawing) · [Performance](#performance)

## Setup

Link `ZyUI` and embed the canvas shaders in your game.

```cmake
include(FetchContent)
FetchContent_Declare(ZyUI GIT_REPOSITORY https://github.com/Zyphryon/UI GIT_TAG main)
FetchContent_MakeAvailable(ZyUI)

target_link_libraries(MyGame PRIVATE ZyUI)
ZyApplyResources(MyGame)
```

Enable `ZY_UI_EXAMPLE` to build `ZyUI_Example`. The [example](Example/Source/Example.hpp) loads a
[layout](Example/Resources/Layout/Controls.ui) and a [theme](Example/Resources/Theme/Example.theme).

### Initialise once

Include `MyGame.Embedded.hpp` in your game. Register the embedded resources before initialising the canvas.
Keep the markup reader, theme and model alive while their widgets use them. This example uses `ZyPlugin::UI`
and assumes the game has mounted `Resources` and loaded the layout shown below into `LayoutText`.

```cpp
ZyRegisterEmbedded(* Content);
mCanvas.Initialize(* this, Colorspace::Linear);

mMarkup = Unique<Markup>::Create(AddressOf(* Content));
ControlModule::Declare(* mMarkup);
mMarkup->SetFont("Body", Content->Load<ZyRender::Font>("Resources://Font/MedievalSharp-Regular.fnt"));

Str Error;
if (!mMarkup->Dress(mTheme, Error) || !mMarkup->Read(LayoutText, Error))
{
    LOG_W("{0}", Error);
    return false;
}

mInterface.SetTheme(AddressOf(mTheme));
mInterface.Attach(* this, Input, AddressOf(Platform.GetWindow()));
ControlModule::Declare(mInterface);

mModel.SetNumber("Settings.Volume", 0.6);
Binder::SetModel(mInterface, AddressOf(mModel));
mInterface.OnChange("Volume", [this](Element Item) { SetVolume(Slider::GetValue(Item)); });
mMarkup->Spawn(mInterface, "Settings");
```

### Each frame

After preparing the render target, update the UI and draw it before committing the graphics commands.
`Width` and `Height` are target dimensions in pixels. `Delta` is elapsed time in seconds.

```cpp
mInterface.Update(Vector2(Width, Height), Delta);
mCanvas.Begin(Width, Height);
mInterface.Draw(mCanvas);
mCanvas.End();
```

## Layouts

A layout contains named templates. A node can name a [built-in widget](Module/UI.Control/Source/UI.Control/Widget),
a registered widget or another template. Define defaults in `Parameters` and reference them with `$Name`.

```json
{
  "Templates": {
    "Setting": {
      "Parameters": {
        "Caption": "Volume"
      },
      "Flow": "Row",
      "Gap": 8,
      "Children": [
        {
          "Widget": "Label",
          "Text": "$Caption",
          "Grow": 1
        },
        {
          "Widget": "Slider",
          "Width": 160,
          "Value": "{Settings.Volume}",
          "Action": "Volume"
        }
      ]
    },
    "Settings": {
      "Layer": "Window",
      "Width": 320,
      "Padding": 12,
      "Children": [
        {
          "Widget": "Setting",
          "Caption": "Music"
        },
        {
          "Widget": "Checkbox",
          "Text": "Show names",
          "Checked": "{Settings.ShowNames}"
        }
      ]
    }
  }
}
```

| Purpose | Fields |
| --- | --- |
| Identity and state | `Name`, `Style`, `Action`, `Hidden`, `Disabled` |
| Flow | `Children`, `Flow`, `Wrap`, `Align`, `Justify`, `Gap`, `Basis`, `Grow`, `Shrink` |
| Size | `Width` and `Height` accept a number, a percentage such as `"50%"` or `"Auto"`. |
| Spacing | `Margin` and `Padding` take one number, `[x, y]` or `[left, top, right, bottom]`. |
| Placement | `Flow` uses normal layout. `Absolute` uses edge offsets. `Overlay` covers the parent's content box. |
| Layers | `Window`, `Popup`, `Modal`, `Tooltip`, `Drag` or a layer registered with `Layers::Declare`. |

`Absolute` and `Overlay` take no space in the flow. Use `Left`, `Top`, `Right` and `Bottom` for absolute offsets.
The interface scales layout units by display density times user scale. `Attach` tracks window DPI.
Use `SetDensity` for manual configuration and `SetScale` for the player's preference.

## Bindings

Set values on the model before `Update`. Model changes refresh widgets silently. A user edit writes back before
observers and actions run.

| Expression | Result |
| --- | --- |
| `{Settings.Volume}` | A typed value, writable on controls that support two-way binding. |
| `{!Settings.ShowNames}` | The opposite flag. |
| `Gold: {Player.Gold:0}` | Text with a number rounded to zero decimal places. Double braces escape braces. |
| `{Party[2].Name}` | The third record's name. In a row, `{Name}` is local and `{/Player.Name}` reads the root. |
| `@Menu.Play` | A translation key. Use `@@` for a literal at sign. |

| Widget | Read from the model | Read and write |
| --- | --- | --- |
| All nodes | `Hidden`, `Disabled` | |
| `Label`, `Button`, `Window`, `Dropdown`, tab | `Text` or `Title` | |
| `Checkbox`, `Radio` | `Text` | `Checked` |
| `Expander` | `Title` | `Expanded` |
| `Slider`, `Spinner`, `Scalar` | `Minimum`, `Maximum` and `Tag` on `Scalar` | `Value` |
| `Progress`, `Swatch` | `Value` | |
| `Image` | `Source`, `Layer`, `Tint`, `Region`, `Opaque`, `Turn` | |
| `Textbox` | `Hint` | `Text` |
| `Listbox`, `Combobox`, `Repeater` | `Items` | `Selected` |
| `Tabs` | | `Selected` |
| Menu item | `Text`, `Icon`, `Hidden`, `Disabled`, `Tooltip`, `Heading` | `Checked` |
| `Menubar` menu | `Text`, `Hidden`, `Disabled` | |

Use `Binder::Attach` in C++ and `Markup::Bind` in a custom widget. Pass a reader for two-way bindings.
`PushScope` and `PopScope` on the markup reader set the record for widgets built between calls.

```cpp
Binder::Attach(Volume, "{Settings.Volume}", Binder::Put<Real32, &Slider::SetValue>(),
               Binder::Take<Real32, &Slider::GetValue>());
```

For translations, load each `.lang` file with `mLexicon.Read("English", Source, Error)` and call
`Binder::SetLexicon(mInterface, AddressOf(mLexicon))`. A file such as `{ "Menu": { "Play": "Play" } }` defines
`@Menu.Play`. Translations can contain bindings. `SetLanguage` refreshes them on the next update.
Missing keys display their name and log once.

## Themes

`Dress(mTheme, Error)` loads the [default theme](Module/UI.Control/Theme/Default.theme).
`Dress(mTheme, ThemeText, Error)` applies your overrides on top. Styles and matching `When` states merge by field.
Palette entries, fonts, images and animations replace namesakes. A `null` font is a slot for `SetFont`.
A failed load keeps the previous theme.

```json
{
  "Colors": {
    "Gold": "#F0D98F"
  },
  "Styles": {
    "Button": {
      "Background": "#2E3645",
      "Radius": 6,
      "Padding": [
        12,
        6
      ],
      "Transition": 0.12,
      "When": {
        "Hover": {
          "Glow": {
            "Color": [
              "Gold",
              0.18
            ],
            "Blur": 8
          }
        },
        "Press": {
          "Scale": 0.97
        }
      }
    },
    "Button.Label": {
      "When": {
        "Hover": {
          "Tint": "Gold"
        }
      }
    }
  }
}
```

`Base` inherits another style. Parts such as `Button.Label` inherit their control's states.
Colours accept palette names, `#RRGGBB`, `#RRGGBBAA`, RGB or RGBA arrays in the range 0–1, or a colour with an
alpha override such as `["Gold", 0.18]`.

### Bar fills

`Progress` and `Slider` draw a track, a `.Fill` child and then a label or thumb. Style the child with the same
`Background`, `Gradient` or `Image` fields as any panel. The track can have its own image.

```json
{
  "Images": {
    "Strip": "Resources://Image/Door.tex"
  },
  "Styles": {
    "Progress.Fill": {
      "Background": "Accent",
      "Radius": 4
    },
    "Slider.Fill": {
      "Image": {
        "Source": "Strip",
        "Region": [
          0,
          0,
          0.5,
          1
        ]
      }
    },
    "Health": {
      "Base": "Progress"
    },
    "Health.Fill": {
      "Base": "Progress.Fill",
      "Background": "#5FB572"
    }
  }
}
```

To **migrate an existing theme**, move `"Fill": "Accent"` from `Health` to `"Health.Fill": { "Background": "Accent" }`.
Use `Health.Label` for its percentage or set `"Labelled": false`. In C++, replace `SetFill` with
`mTheme.Define("Health.Fill").Normal.SetBackground(Tint)`.
For textures, use `SetImage`, `SetRegion`, `SetLayer` and `SetImageTint` on the same style.
Set the value with `Progress::SetValue` or `Slider::SetValue`. The separate `Bar` facet is gone.

At 50%, the fill shows the left half of the selected texture region. The reusable `Look::Region` crops both
the painted box and its backdrop. Changing the fill fraction alone leaves layout intact.

### Effects, images and sounds

| Field | Behaviour |
| --- | --- |
| `Gradient` | `From`, `To` and `Angle`, 0° up and 90° right. `"Text": true` colours the text instead of the box. |
| `Shadow`, `Glow`, `InnerGlow` | Set `Color` and `Blur`. Shadows add `Offset` and `Spread`. `"Shadow": {}` clears it. |
| `Scale`, `Rotate`, `Translate` | Transform drawing only. Layout and hit testing use the original box. |
| `Transition` | Seconds or an object with `Duration`, `Delay` and `Easing`. The new state sets the transition. |
| `Animation`, `Enter`, `Exit` | Run a named clip while active, on show or on hide. Exiting elements ignore input. |
| `Image` | Use an address, an `Images` name or an object with `Source`, `Region`, `Slice`, `Tint` and `Layer`. |
| `Sounds` | Map `Hover`, `Press`, `Click`, `Focus`, `Change`, `Open` or `Close` to sound addresses. |

Transitions interpolate colours, opacity, borders, radii, gradients, halos and transforms. Layout and font changes
apply immediately. In `Animations`, give each clip a `Duration` and `Keys` with `At` in 0–1 or percentages.
`Repeat` counts runs, 0 loops forever and `Alternate` reverses every other run. The default clips are `FadeIn`,
`FadeOut`, `Drop`, `Pop`, `Pulse` and `Spin`.

Image variants can override individual fields. `Slice` sets nine-slice borders in source pixels.
An empty image or sound address clears an inherited value.

## Lists

Use `Listbox` or `Combobox` for short lists. Both accept literal strings or a model list with `ItemText`,
`ItemHidden` and `ItemDisabled`. `Selected` counts hidden items and uses `-1` for no selection.

Use `Repeater` for long lists. It reuses visible rows, so bind every field that varies between records.
`Items` names a model list and `ItemTemplate` accepts a template name or an inline node.

```json
{
  "Widget": "Repeater",
  "Name": "Bag",
  "Height": 240,
  "ItemHeight": 32,
  "Items": "{Inventory}",
  "Selected": "{Ui.Picked}",
  "Multiple": true,
  "ItemTemplate": {
    "Flow": "Row",
    "Gap": 8,
    "Children": [
      {
        "Widget": "Label",
        "Text": "{Name}",
        "Grow": 1
      },
      {
        "Widget": "Label",
        "Text": "×{Count:0}"
      }
    ]
  }
}
```

- Give the list a height. Omit `ItemHeight` to measure the first row. Set `Columns` or `ItemWidth` for a grid.
- `Multiple` enables Ctrl and Shift selection. `RightPick` controls whether a right click changes the selection.
- Use `RowStates` to map states to record fields. The `.Item` style receives `Selected` for picked rows.
- Enter or double-click sends `Signal::kActivate`. F2 sends `Repeater::kRename`. `Content` holds the record path.
- `Model::Mirror` matches records by stable key, preserving local state when the collection changes.
  `Repeater::GetKey` returns the key for a control inside a row.

```cpp
mModel.Mirror("Inventory", mItems,
    [](ConstRef<Item> Entry) { return Entry.Id; },
    [](Ref<Model> Row, ConstRef<Item> Entry)
    {
        Row.SetText("Name", Entry.Name);
        Row.SetNumber("Count", Entry.Count);
    });
```

## Input

Events bubble from the target to its ancestors. Each control runs its behaviour, observers and named action in order.
`OnClick` and `OnChange` handle that control's own signal and let it bubble. `Bind` receives raw events and can stop
propagation. Registering a second handler for the same action replaces the first. `IsBound` checks for a handler.

| Input | Default action |
| --- | --- |
| Tab / Shift+Tab | Cycle through enabled, visible controls in layout order. |
| Arrows | Move focus in the given direction unless the current control handles the key. |
| Enter / Space | Activate the focused control. |
| Escape | Close the front popup or modal. |
| Page Up / Page Down / Home / End | Scroll the containing view. |
| Gamepad | Map buttons to `Navigate`, `Activate`, `Cancel`, `NextFocus` and `PreviousFocus`. |

`Shortcuts` maps chords to actions. `AddShortcut` registers them in code. Use `Hover`, `Focus` or `Anywhere` for
the scope and enable `Typing` to run a shortcut while editing. `AnyButton` accepts additional pointer buttons.
`Hover` on a control enables pointer enter, move and leave events.

### Text and scrolling

A `Textbox` supports selection, clipboard shortcuts and word navigation. Double-click selects a word and triple-click
selects all. Configure `Multiline`, `Immutable`, `Numeric`, `Limit` and `Hint`. Escape restores the original text.
For a label, `"Overflow": "Ellipsis"` shortens lines that exceed its width.

`Scroller` shows bars as needed. Set `Horizontal` to allow sideways scrolling or `Follow` to keep a log at its end.
`Scrollbar` controls a named `Target`. A stable `Name` restores the scroll position of a rebuilt `Scroller`,
`Repeater`, `Grid` or `Outline` and the open state of an `Expander`.

### Drag and drop, tooltips, menus and dialogs

| Feature | Configuration |
| --- | --- |
| Drag and drop | `Drag` holds the payload. `DragKind` matches `Drop` on a target. `DragTemplate` sets the preview. |
| Tooltip | Use text, a binding or a template name. `Tooltip::SetDelay` changes the default half-second delay. |
| Context menu | `ContextMenu` accepts a menu template or an item list. `Menu::GetSubject` returns the source. |
| Menus | `Menubar` opens a menu per title. `Dropdown` opens its `Items` after its own click action. |
| Dialog | Set `Message` and `Buttons`. Enter activates the `Default` button and Escape activates `Cancel`. |
| Window | Set `Resizable` and `Minimum`. Stop `Window::kClose` to keep the window open. |

Drag sources receive `kStart` and `kEnd`. Targets receive `kEnter`, `kLeave` and `kDrop`.
`Event::Other` identifies the other element. Escape cancels a drag.

Menu items accept `Text`, `Action`, `Shortcut`, `Icon`, `Tooltip`, `Heading`, `Hidden` and `Disabled`.
Use `"-"` for a separator, `Items` for a submenu and `Checked` for a toggle that keeps the menu open.

## Editor widgets

| Widget | Usage |
| --- | --- |
| `Grid` | Set `Columns` with `Key`, `Title`, `Width`, `Minimum` or a `Cell` template. Sorting keeps model order. |
| `Outline` | `Nested` names the child list. Load on `kExpand`. Use `GetLanding` on `kDrop` to move records. |
| `Splitter` | Set pane `Size` in units or percentages. Unspecified panes share the rest. Double-click a bar to fold. |
| `Dock` | Give panels a `Name`, `Title` and `Side` of `Left`, `Right`, `Top`, `Bottom`, `Center` or `Float`. |
| `Tabs` | `Closable` adds a close button. Stop `Tabs::kClose` to keep a tab open. |
| `Scalar` | Set `Decimals`, `Minimum`, `Maximum` and an optional `Tag`. Combine fields for vectors. |
| `Swatch` | Display a bound colour or `#RRGGBBAA` over a checkerboard. |

Use `Save` and `Load` on `Splitter` and `Dock` to persist layouts. For undo, group `kChange` events between
`Signal::kBegin` and `Signal::kEnd`. Text fields send `kCommit` on commit or focus loss.

## Drawing

Use `Image` for content or `Image::CreateView` for a GPU texture you keep alive. `Region` selects
`[u0, v0, u1, v1]` and `Layer` selects an array slice. A bound region reads four numbers as text.
`Fit` accepts `Stretch`, `Contain` or `Cover`. `Filter` accepts `Linear` or `Point`. `Turn` rotates 90° clockwise
and swaps the measured dimensions. `Flip` mirrors the image vertically.

`Canvas` draws shapes, images and text with transforms and clips. Attach a `Sketch` to draw a custom overlay
each frame inside an element.

```cpp
Element View = Image::CreateView(Panel, Renderer.GetTarget());
View.Add<Sketch>().Code = Painter::Draw::Create<&Overlay::Draw>(this);
```

## Performance

- Spawn once and update the model. Setting an unchanged value preserves its revision and avoids a binding refresh.
- Reuse the interface and canvas. Buffers grow on demand and retain capacity. A larger frame, longer string,
  new widget or large callback capture can allocate.
- `OnClick` and `OnChange` retain one callback per registration. A handler can safely replace or unbind itself.
  Raw handlers and observers are copied for dispatch, so keep their captures small.
- Unchanged subtrees replay recorded drawing commands. The canvas still writes visible quads to the frame's
  vertex buffer. With depth enabled it orders them directly in that buffer.
- A styled fill adds one child per bar. The extra draw traversal matters most when many bars change together.
  Disable `Labelled` when a progress bar needs no percentage.

## Extending

`ZyUI` links all five modules. You can also link individual targets.

| Target | Responsibilities and extension points |
| --- | --- |
| `ZyUI_Core` | Tree, layout, input and drawing. Use `AddStage`, `AddMeasurer`, `AddDrawer` and `AddApplier`. |
| `ZyUI_Data` | Models, bindings and translations. Use `Binder::Attach` for custom readers and writers. |
| `ZyUI_Markup` | Themes and layouts. Use `Markup::Register` for widgets and `AddField` for node fields. |
| `ZyUI_Gesture` | Drag and drop, tooltips and context menus. |
| `ZyUI_Control` | Built-in widgets and the default theme. |

Use `States::Declare` and `Layers::Declare` for custom states and layers. `Identify` creates a signal ID.
`Pointer::AddHook` intercepts input and `Dispatcher::AddListener` observes events.

## License

[MIT](LICENSE).