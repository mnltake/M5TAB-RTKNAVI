# M5TAB RTKNAVI Git管理

## 初期状態

- 基準: v0.7.3 (時計の中央下表示)
- main: 基準ソースと履歴
- タグ: v0.7.3
- v073本体のPCテスト18件は合格。Tab5統合ビルド・実機は未確認。
- 過去ZIPは別途保存。v069は実機動作確認済みの復旧用。
- SDK: pioarduino 55.03.37 / Arduino 3.3.7 / C:/pio-tab5-ble

## WindowsのPowerShell

ダウンロードした M5TAB-RTKNAVI_v073.bundle が現在のフォルダにある場合:

```powershell
git clone .\M5TAB-RTKNAVI_v073.bundle M5TAB-RTKNAVI
cd M5TAB-RTKNAVI
git status
git tag
code .
```

BundleはGitの履歴・タグを含むファイル。普通のZIPと違いcloneすると.gitも作られる。
VS Codeでフォルダを開き、いつも通りPlatformIOを使う。

## SDカード設定

config.example.iniをコピーしてconfig.iniに改名し、
自分のPCで認証情報を入力してSDカードのルートへコピー。
すでに使っているSDカードのconfig.iniはそのまま利用可能。
Gitには実際のconfig.iniを登録しない。
SHP圃場データやファームウェアビルド結果も登録しない。

## GitHubに移行（任意、非公開推奨）

GitHubで新規の空のPrivate repositoryを作成（例 M5TAB-RTKNAVI）。
READMEや.gitignore等で初期化しない。以下の YOUR-NAME は自分のアカウント名に置換。
bundleからcloneするとoriginはbundleを指すため、GitHub URLに変更する。

```powershell
git remote set-url origin https://github.com/YOUR-NAME/M5TAB-RTKNAVI.git
git push -u origin main
git push origin --tags
```

GitHubに未ログインの場合はGit Credential Manager等の正規認証を使う。
認証情報をチャットに貼らない。

## 開発の流れ

1. mainを最新にする（GitHub移行後はgit pull）。
2. 次の変更をコミット。変更が大きい場合は作業ブランチを作る。
3. ビルドと実機動作を確認。
4. 動作確認済みのバージョンにはタグを付け、GitHubへpushする。

```powershell
git switch -c feature/next-change
git status
git diff
git add src include test README.md
git commit -m "変更内容を記載"
```

GitHubで作業ブランチ・PRを使う場合、レビュー後mainに取り込み、
確認済みの版に対応するタグを付ける（例：v0.7.4）。
実機確認なしの版は未検証と明記する。履歴を強制書換えしない。

復旧はタグを使い、普段の開発ブランチと分離する:

```powershell
git switch -c rollback-v073 v0.7.3
```

ChatGPTとの今後の共同作業には、GitHub Privateリポジトリを接続し、
利用可能なリポジトリのURLを共有する。ローカルだけの場合は、
ChatGPTからユーザーPCのファイルを直接同期できない場合がある。
