# UNO

用 SFML 与 C++ 重構的本地 UNO。你对阵三名电脑，规则包含跳过、反转、+2 叠加、变色、+4，以及叫 UNO。

## 重構重点

- 规则引擎与画面分离：`Match` 负责对局，`App` 只处理输入和绘制
- 去掉全局状态、阻塞式 `sleep` 和 Windows 专用对话框
- 摸牌堆与弃牌堆分开，弃牌堆用完才洗回
- 万能牌单独记录当前颜色，不再把变色牌当成红牌
- 存档保存完整对局状态，路径为 `saves/uno-save.txt`
- 默认用程序绘制牌面，不再依赖未入库的原版素材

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

- 菜单：开始游戏、玩法介绍、关于、读取存档
- 点击手牌出牌，点击中央牌堆摸牌
- 打出万能牌后选择颜色
- 只剩一张牌时点击「叫 UNO」
- 对局中可保存，回到菜单后可读取

## 自定义

把下面文件放到运行目录的 `resources/` 即可覆盖默认外观：

- `background.jpg` 菜单背景
- `game.png` 牌桌背景
- `bgm.ogg` 背景音乐

界面字体使用 `resources/UnoUI.otf`（Noto Sans SC 子集，SIL Open Font License）。
