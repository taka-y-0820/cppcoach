#include "configmanager.h"
#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QDebug>

ConfigManager& ConfigManager::instance() {
    static ConfigManager instance;
    return instance;
}

ConfigManager::ConfigManager() {
    ensureConfigDir();
    loadConfig();
}

ConfigManager::~ConfigManager() {
    // デストラクタ時の自動保存は任意
}

int ConfigManager::getTimeoutMs() const {
    return timeoutMs;
}

QString ConfigManager::getCompilerPath() const {
    return compilerPath;
}

QString ConfigManager::getProjectsDir() const {
    return projectsDir.isEmpty() ?
               QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation) + "/cppcoach_projects"
                                 : projectsDir;
}

int ConfigManager::getMaxTestCases() const {
    return maxTestCases;
}

bool ConfigManager::isAutoSaveEnabled() const {
    return autoSaveEnabled;
}

void ConfigManager::setTimeoutMs(int ms) {
    if (ms > 0) {
        timeoutMs = ms;
        configJson["timeoutMs"] = ms;
    }
}

void ConfigManager::setCompilerPath(const QString& path) {
    if (!path.isEmpty()) {
        compilerPath = path;
        configJson["compilerPath"] = path;
    }
}

void ConfigManager::setProjectsDir(const QString& dir) {
    if (!dir.isEmpty()) {
        projectsDir = dir;
        configJson["projectsDir"] = dir;
    }
}

void ConfigManager::setMaxTestCases(int max) {
    if (max > 0) {
        maxTestCases = max;
        configJson["maxTestCases"] = max;
    }
}

void ConfigManager::setAutoSaveEnabled(bool enabled) {
    autoSaveEnabled = enabled;
    configJson["autoSaveEnabled"] = enabled;
}

QString ConfigManager::getConfigDirPath() const {
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/.cppcoach";
}

QString ConfigManager::getConfigFilePath() const {
    return getConfigDirPath() + "/config.json";
}

void ConfigManager::ensureConfigDir() {
    QString configDir = getConfigDirPath();
    QDir dir;
    if (!dir.exists(configDir)) {
        dir.mkpath(configDir);
    }
}

void ConfigManager::loadConfig() {
    QString configPath = getConfigFilePath();
    QFile configFile(configPath);

    if (!configFile.exists()) {
        createDefaultConfig();
        return;
    }

    if (!configFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning() << "Failed to open config file:" << configPath;
        createDefaultConfig();
        return;
    }

    QByteArray data = configFile.readAll();
    configFile.close();

    QJsonDocument doc = QJsonDocument::fromJson(data);
    if (!doc.isObject()) {
        qWarning() << "Invalid config file format";
        createDefaultConfig();
        return;
    }

    configJson = doc.object();

    // JSON から設定値を読み込み
    timeoutMs = configJson.value("timeoutMs").toInt(2000);
    compilerPath = configJson.value("compilerPath").toString("C:/Qt/Tools/mingw1310_64/bin/g++.exe");
    projectsDir = configJson.value("projectsDir").toString("");
    maxTestCases = configJson.value("maxTestCases").toInt(1000);
    autoSaveEnabled = configJson.value("autoSaveEnabled").toBool(true);

    qDebug() << "Config loaded from:" << configPath;
}

void ConfigManager::saveConfig() {
    ensureConfigDir();
    QString configPath = getConfigFilePath();

    QFile configFile(configPath);
    if (!configFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
        qWarning() << "Failed to write config file:" << configPath;
        return;
    }

    // 設定値をJSONに反映
    configJson["timeoutMs"] = timeoutMs;
    configJson["compilerPath"] = compilerPath;
    configJson["projectsDir"] = projectsDir;
    configJson["maxTestCases"] = maxTestCases;
    configJson["autoSaveEnabled"] = autoSaveEnabled;
    configJson["version"] = "1.0";

    QJsonDocument doc(configJson);
    configFile.write(doc.toJson());
    configFile.close();

    qDebug() << "Config saved to:" << configPath;
}

void ConfigManager::createDefaultConfig() {
    configJson = QJsonObject();
    configJson["timeoutMs"] = 2000;
    configJson["compilerPath"] = "C:/Qt/Tools/mingw1310_64/bin/g++.exe";
    configJson["projectsDir"] = "";
    configJson["maxTestCases"] = 1000;
    configJson["autoSaveEnabled"] = true;
    configJson["version"] = "1.0";

    saveConfig();
    qDebug() << "Default config created";
}

void ConfigManager::resetToDefaults() {
    timeoutMs = 2000;
    compilerPath = "C:/Qt/Tools/mingw1310_64/bin/g++.exe";
    projectsDir = "";
    maxTestCases = 1000;
    autoSaveEnabled = true;

    createDefaultConfig();
}
