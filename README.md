# UNO

用 SFML 与 C++ 重構的本地 UNO。你对阵三名电脑，规则包含跳过、反转、+2 叠加、变色、+4，以及叫 UNO。

## 重構重点

- 规则引擎与画面分离：`Match` 负责对局，`App` 只处理输入和绘制
- 去掉全局状态、阻塞式 `sleep` 和 Windows 专用对话框
- 摸牌堆与弃牌堆分开，弃牌堆用完才洗回
- 万能牌单独记录当前颜色，不再把变色牌当成红牌
- 存档保存完整对局状态，路径为 `saves/uno-save.txt`
- 使用原版牌面、背景、音效和动画素材
- 获胜礼花用 SFML 粒子在游戏窗口内绘制

## 依赖

- CMake 3.16+
- C++17 编译器
- SFML 2.6（graphics / window / system / audio）

macOS 可用 Homebrew：

```bash
brew install cmake sfml@2
```

Windows 请先安装 [SFML 2.6](https://www.sfml-dev.org/download/sfml/2.6.1/)，再用 CMake 指定 `SFML_DIR`。

## 构建

```bash
cmake -B build -DCMAKE_PREFIX_PATH=/opt/homebrew/opt/sfml@2
cmake --build build
./build/uno
```

运行规则测试：

```bash
cmake --build build --target uno_tests
./build/uno_tests
```

Windows 示例：

```bat
cmake -B build -DSFML_DIR=C:\SFML-2.6.1\lib\cmake\SFML
cmake --build build --config Release
```

## 操作

- 菜单使用原版按钮图：开始游戏、玩法介绍、关于、读取存档
- 点击手牌出牌，点击中央牌堆摸牌
- 打出万能牌后选择颜色
- 只剩一张牌时点击原版 UNO 按钮，或按 `U`
- 对局中可保存，回到菜单后可读取
- 快捷键：`S` 保存，`空格` 摸牌或跳过，`Esc` 返回
- 你获胜后会在窗口里播放礼花，不再打开外部网页

## 素材

`resources/` 使用原版游戏素材：牌面 `deck.png`、牌背 `uno.png`、菜单背景 `background.jpg`、牌桌 `game.png`、原版按钮图、音效和动画。界面只调整排版和交互，不改这些素材文件。

界面优先使用 `resources/OPPOSans.ttf`，找不到时回退到 `resources/UnoUI.otf`。
