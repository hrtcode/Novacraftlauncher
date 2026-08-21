#include "crashanalyzer.h"

#include <QFile>
#include <QDir>
#include <QStandardPaths>
#include <QFileInfo>
#include <QRegularExpression>
#include <QDebug>

CrashAnalyzer::CrashAnalyzer(QObject *parent) : QObject(parent) {}

void CrashAnalyzer::addFinding(const QString &type, const QString &module,
                                const QString &msg, const QString &suggestion, int sev)
{
    auto *f = new CrashFinding;
    f->m_type = type;
    f->m_module = module;
    f->m_message = msg;
    f->m_suggestion = suggestion;
    f->m_severity = sev;
    m_findings.append(f);
    m_qml.append(f);
}

QStringList CrashAnalyzer::listCrashFiles() const
{
    const QString crashDir = QDir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation))
                                .filePath("crash-reports");
    QDir d(crashDir);
    if (!d.exists()) return {};
    const QFileInfoList list = d.entryInfoList({"*.txt", "*.log"}, QDir::Files, QDir::Time);
    QStringList out;
    for (const QFileInfo &fi : list) out << fi.absoluteFilePath();
    return out;
}

void CrashAnalyzer::analyzeLatest()
{
    const QStringList files = listCrashFiles();
    if (files.isEmpty()) {
        emit notify("没有找到崩溃日志");
        return;
    }
    analyze(files.first());
}

void CrashAnalyzer::analyze(const QString &crashFilePath)
{
    qDeleteAll(m_findings); m_findings.clear(); m_qml.clear();
    m_path = crashFilePath;
    emit crashFilePathChanged();
    QFile f(crashFilePath);
    if (!f.open(QIODevice::ReadOnly)) { emit error("无法读取崩溃日志"); return; }
    const QString text = QString::fromLocal8Bit(f.readAll());
    f.close();
    analyzeText(text);
    if (m_findings.isEmpty()) {
        addFinding("unknown", "?", "未发现已知崩溃模式",
                   "请将崩溃日志发送给社区寻求帮助", 1);
    }
    int errs = 0, warns = 0;
    for (auto *f : m_findings) {
        if (f->severity() == 2) ++errs;
        else if (f->severity() == 1) ++warns;
    }
    m_summary = QStringLiteral("发现 %1 个错误，%2 个警告").arg(errs).arg(warns);
    emit findingsChanged();
    emit notify(m_summary);
}

void CrashAnalyzer::analyzeText(const QString &text)
{
    // 1) OutOfMemoryError
    if (text.contains("OutOfMemoryError", Qt::CaseInsensitive) ||
        text.contains("Java heap space", Qt::CaseInsensitive)) {
        addFinding("oom", "JVM", "内存不足",
                   "在「设置 → Java」中提高 -Xmx 内存分配（建议 4G 以上）", 2);
    }
    // 2) StackOverflowError
    if (text.contains("StackOverflowError")) {
        addFinding("stackoverflow", "JVM", "栈溢出",
                   "通常是模组递归错误，尝试移除最新安装的模组", 2);
    }
    // 3) NoClassDefFoundError
    QRegularExpression noClass("NoClassDefFoundError:\\s*([\\w\\.$]+)");
    auto it = noClass.globalMatch(text);
    while (it.hasNext()) {
        const QString cls = it.next().captured(1);
        if (cls.contains("fabric") || cls.contains("forge") || cls.contains("quilt")) {
            addFinding("missing_class", cls, "缺少类（可能版本不匹配）",
                       "检查 mod 是否匹配游戏版本与加载器版本", 2);
        }
    }
    // 4) OpenGL / 显卡
    if (text.contains("Pixel format not accelerated", Qt::CaseInsensitive) ||
        text.contains("Failed to find an accelerated OpenGL") ||
        text.contains("GL_INVALID")) {
        addFinding("opengl", "显卡驱动", "OpenGL 加速不可用",
                   "更新显卡驱动；在启动参数加 -Dorg.lwjgl.opengl.Display.allowSoftwareOpenGL=true", 2);
    }
    // 5) Mod 冲突关键字
    if (text.contains("Mixin", Qt::CaseSensitive) &&
        text.contains("already applied", Qt::CaseSensitive)) {
        addFinding("mixin_conflict", "Mixin", "多个模组修改同一文件",
                   "移除冲突的 mod（看上面日志里 @Mixin 名字）", 2);
    }
    // 6) OptiFine 兼容
    if (text.contains("OptiFine") && text.contains("Forge", Qt::CaseInsensitive)) {
        addFinding("optifine", "OptiFine", "OptiFine 与 Forge 不兼容",
                   "OptiFine 在 Forge 上需配合 OptiForge 使用", 1);
    }
    // 7) 内存分配不足
    QRegularExpression memR("Cannot allocate memory");
    if (memR.match(text).hasMatch()) {
        addFinding("system_memory", "系统", "系统内存不足",
                   "关闭其他占用内存的程序", 1);
    }
    // 8) 显卡信息
    if (text.contains("Intel HD Graphics") || text.contains("Intel(R) HD Graphics")) {
        addFinding("weak_gpu", "显卡", "检测到 Intel 集显",
                   "建议关闭光影 / 视距，启用快速图形模式", 1);
    }
    // 9) 找不到 mod
    QRegularExpression missingMod("Mod\\s+([\\w-]+)\\s+is missing");
    auto it2 = missingMod.globalMatch(text);
    while (it2.hasNext()) {
        const QString m = it2.next().captured(1);
        addFinding("missing_mod", m, "缺少 mod",
                   "在整合包中找到 " + m + " 并重新安装", 2);
    }
    // 10) 找不到资源
    if (text.contains("could not be loaded") && text.contains("shader", Qt::CaseInsensitive)) {
        addFinding("shader", "光影", "光影加载失败",
                   "尝试更换为较低版本的光影", 1);
    }
}
