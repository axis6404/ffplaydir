# ffplaydir

右クリックからフォルダ内の動画をffplayでalphanumeric順（数字とか自然にした順番）に連続再生するツール。

📌 **Language / 言語**
- [🇯🇵 日本語説明 (Japanese)](#-日本語説明-japanese)
- [🇺🇸 English Description](#-english-description)

---

## 🇯🇵 日本語説明 (Japanese)

### ⚙️ 必要環境
動作には以下のパッケージが必要です。ビルド・実行の前にインストールしてください。
- `libx11-dev` (コンパイル用)
- `ffmpeg` (`ffplay`)
- `xtrace`

```bash
# Ubuntu / Debian / Linux Mint での導入例
sudo apt update
sudo apt install build-essential libx11-dev ffmpeg xtrace
```

### 🚀 インストール方法
デフォルトで `~/.local/bin` に入るため、**sudo（管理者権限）は不要**です。

```bash
git clone https://github.com
cd ffplaydir
make
make install
```
*※ `~/.local/bin` にパスが通っていることを確認してください。*

#### 🗑️ アンインストール
```bash
make uninstall
```

### ⌨️ 操作方法
動画再生中のキーボード操作です。

- **`n`** : 次の動画へ
- **`b`** : 前の動画へ
- **`q`** / **`Esc`** / **閉じるボタン** : 終了

#### 🤝 謝辞
- **Google Gemini**: このプロジェクトは、AIアシスタントとしてGoogle Geminiの協力を得て開発されました。

---

## 🇺🇸 English Description

A lightweight tool for X11 to continuously play videos in a folder using ffplay in alphanumeric order.

### ⚙️ Dependencies
The following packages are required before installation:
- `libx11-dev` (for compilation)
- `ffmpeg` (`ffplay`)
- `xtrace`

```bash
# Example for Ubuntu / Debian / Linux Mint
sudo apt update
sudo apt install build-essential libx11-dev ffmpeg xtrace
```

### 🚀 Installation
No `sudo` required. Installed to `~/.local/bin` by default.

```bash
git clone https://github.com
cd ffplaydir
make
make install
```
*Note: Make sure `~/.local/bin` is in your PATH.*

#### 🗑️ Uninstall
```bash
make uninstall
```

### ⌨️ Controls
Controls during playback:

- **`n`** : Next video
- **`b`** : Previous video
- **`q`** / **`Esc`** / **Close Button** : Exit

#### 🤝 Acknowledgments
- **Google Gemini**: Developed with the assistance of Google Gemini AI.
