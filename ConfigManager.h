#ifndef CONFIGMANAGER_H
#define CONFIGMANAGER_H

#include <QString>
#include <QJsonObject>
#include <QJsonDocument>
#include <QSettings>

/**
 * @class ConfigManager
 * @brief アプリケーション設定の管理クラス
 *
 * 設定ファイルをJSON形式で ~/.cppcoach/config.json に保存します
 * - タイムアウト時間
 * - コンパイラパス
 * - その他の競プロ環境設定
 */
class ConfigManager {
public:
    static ConfigManager& instance();

    // ゲッター
    int getTimeoutMs() const;
    QString getCompilerPath() const;
    QString getProjectsDir() const;
    int getMaxTestCases() const;
    bool isAutoSaveEnabled() const;

    // セッター
    void setTimeoutMs(int ms);
    void setCompilerPath(const QString& path);
    void setProjectsDir(const QString& dir);
    void setMaxTestCases(int max);
    void setAutoSaveEnabled(bool enabled);

    // ファイル操作
    void loadConfig();
    void saveConfig();
    void resetToDefaults();

    // その他
    QString getConfigFilePath() const;
    QString getConfigDirPath() const;

private:
    ConfigManager();
    ~ConfigManager();

    // コピーとムーブを禁止
    ConfigManager(const ConfigManager&) = delete;
    ConfigManager& operator=(const ConfigManager&) = delete;

    void ensureConfigDir();
    void createDefaultConfig();

    // メンバ変数
    int timeoutMs = 2000;                                    // AtCoder標準: 2秒
    QString compilerPath = "C:/Qt/Tools/mingw1310_64/bin/g++.exe";
    QString projectsDir;
    int maxTestCases = 1000;                                 // 大量テストケース対応
    bool autoSaveEnabled = true;

    QJsonObject configJson;
};

#endif // CONFIGMANAGER_H
