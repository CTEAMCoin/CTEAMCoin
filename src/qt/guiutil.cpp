// Copyright (c) 2011-2014 The Bitcoin developers
// Copyright (c) 2014-2015 The Dash developers
// Copyright (c) 2015-2021 The PIVX Core developers
// Copyright (c) 2026 The CTEAM Core developers
// Distributed under the MIT/X11 software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#include "guiutil.h"

#include "bitcoinaddressvalidator.h"
#include "bitcoinunits.h"
#include "guiconstants.h"
#include "qvalidatedlineedit.h"
#include "walletmodel.h"

#include "policy/policy.h"
#include "primitives/transaction.h"
#include "protocol.h"
#include "script/script.h"
#include "script/standard.h"
#include "util/system.h"

#ifdef WIN32
#ifdef _WIN32_WINNT
#undef _WIN32_WINNT
#endif
#define _WIN32_WINNT 0x0A00
#ifdef _WIN32_IE
#undef _WIN32_IE
#endif
#define _WIN32_IE 0x0A00
#define WIN32_LEAN_AND_MEAN 1
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include "shellapi.h"
#include "shlobj.h"
#include "shlwapi.h"
#endif

#include <QAbstractItemView>
#include <QApplication>
#include <QClipboard>
#include <QDateTime>
#include <QDesktopServices>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QDir>
#include <QFileDialog>
#include <QSaveFile>
#include <QFont>
#include <QLineEdit>
#include <QScreen>
#include <QSettings>
#include <QStandardPaths>
#include <QTextDocument> // for Qt::mightBeRichText
#include <QThread>
#include <QUrlQuery>
#include <QMouseEvent>

#define URI_SCHEME "cteam"
#define URI_SCHEME_FALLBACK "pivx"

#if defined(Q_OS_MAC)

#include <QProcess>

void ForceActivation();
#endif

namespace GUIUtil
{
QString dateTimeStr(const QDateTime& date)
{
    return QLocale().toString(date.date(), QLocale::ShortFormat) + QString(" ") + date.toString("hh:mm");
}

QString dateTimeStrWithSeconds(const QDateTime& date)
{
    return QLocale().toString(date.date(), QLocale::ShortFormat) + QString(" ") + date.toString("hh:mm:ss");
}

QString dateTimeStr(qint64 nTime)
{
    return dateTimeStr(dateTimeFromTimeT(nTime));
}

QDateTime dateTimeFromTimeT(qint64 nTime)
{
#if (QT_VERSION >= QT_VERSION_CHECK(5, 8, 0))
    return QDateTime::fromSecsSinceEpoch(nTime);
#else
    return QDateTime::fromTime_t(static_cast<uint>(nTime));
#endif
}

QFont bitcoinAddressFont()
{
    QFont font("Monospace");
    font.setStyleHint(QFont::Monospace);
    return font;
}

/**
 * Parse a string into a number of base monetary units and
 * return validity.
 * @note Must return 0 if !valid.
 */
static CAmount parseValue(const QString& text, int displayUnit, bool* valid_out)
{
    CAmount val = 0;
    bool valid = BitcoinUnits::parse(displayUnit, text, &val);
    if (valid) {
        if (val < 0 || val > BitcoinUnits::maxMoney())
            valid = false;
    }
    if (valid_out)
        *valid_out = valid;
    return valid ? val : 0;
}

/**
 * Returns 0 if the value is invalid
 */
CAmount parseValue(const QString& amount, int displayUnit)
{
    bool isValid = false;
    CAmount value = GUIUtil::parseValue(amount, displayUnit, &isValid);
    return isValid ? value : 0;
}

QString formatBalance(CAmount amount, int nDisplayUnit, bool isZpiv)
{
    return (amount == 0) ? ("0.00 " + BitcoinUnits::name(nDisplayUnit, isZpiv)) : BitcoinUnits::floorHtmlWithUnit(nDisplayUnit, amount, false, BitcoinUnits::separatorAlways, true, isZpiv);
}

QString formatBalanceWithoutHtml(CAmount amount, int nDisplayUnit, bool isZpiv)
{
    return (amount == 0) ? ("0.00 " + BitcoinUnits::name(nDisplayUnit, isZpiv)) : BitcoinUnits::floorWithUnit(nDisplayUnit, amount, false, BitcoinUnits::separatorAlways, true, isZpiv);
}

void setupAddressWidget(QValidatedLineEdit* widget, QWidget* parent)
{
    parent->setFocusProxy(widget);

    widget->setFont(bitcoinAddressFont());
    // We don't want translators to use own addresses in translations
    // and this is the only place, where this address is supplied.
    widget->setPlaceholderText(QObject::tr("Enter CTEAM address (e.g. %1)").arg("D7VFR83SQbiezrW72hjcWJtcfip5krte2Z"));
    widget->setValidator(new BitcoinAddressEntryValidator(parent));
    widget->setCheckValidator(new BitcoinAddressCheckValidator(parent));
}

void setupAmountWidget(QLineEdit* widget, QWidget* parent)
{
    QRegularExpression rx("^(\\d{0,8})((\\.|,)\\d{1,8})?$");
    QValidator *validator = new QRegularExpressionValidator(rx, widget);
    widget->setValidator(validator);
}

void updateWidgetTextAndCursorPosition(QLineEdit* widget, const QString& str)
{
    const int cpos = widget->cursorPosition();
    widget->setText(str);
    if (cpos > str.size()) return;
    widget->setCursorPosition(cpos);
}

bool parseBitcoinURI(const QUrl& uri, SendCoinsRecipient* out)
{
    // return if URI is not valid or does not use a recognized scheme
    if (!uri.isValid())
        return false;
    const QString scheme = uri.scheme();
    if (scheme != QString(URI_SCHEME) && scheme != QString(URI_SCHEME_FALLBACK))
        return false;

    SendCoinsRecipient rv;
    rv.address = uri.path();
    // Trim any following forward slash which may have been added by the OS
    if (rv.address.endsWith("/")) {
        rv.address.truncate(rv.address.length() - 1);
    }
    rv.amount = 0;

    QUrlQuery uriQuery(uri);
    QList<QPair<QString, QString> > items = uriQuery.queryItems();
    for (QList<QPair<QString, QString> >::iterator i = items.begin(); i != items.end(); i++)
    {
        bool fShouldReturnFalse = false;
        if (i->first.startsWith("req-")) {
            i->first.remove(0, 4);
            fShouldReturnFalse = true;
        }

        if (i->first == "label") {
            rv.label = i->second;
            fShouldReturnFalse = false;
        }
        if (i->first == "message") {
            rv.message = i->second;
            fShouldReturnFalse = false;
        } else if (i->first == "amount") {
            if (!i->second.isEmpty()) {
                if (!BitcoinUnits::parse(BitcoinUnits::PIV, i->second, &rv.amount)) {
                    return false;
                }
            }
            fShouldReturnFalse = false;
        }

        if (fShouldReturnFalse)
            return false;
    }
    if (out) {
        *out = rv;
    }
    return true;
}

bool parseBitcoinURI(QString uri, SendCoinsRecipient* out)
{
    // Normalize known URI prefixes to a QUrl-compatible scheme.
    //
    // cteam starts with a digit and is not a valid URI scheme for QUrl parsing, so map it
    // to an internal fallback scheme before parsing.
    if (uri.startsWith(URI_SCHEME "://", Qt::CaseInsensitive)) {
        uri.replace(0, std::strlen(URI_SCHEME) + 3, URI_SCHEME_FALLBACK ":");
    } else if (uri.startsWith(URI_SCHEME ":", Qt::CaseInsensitive)) {
        uri.replace(0, std::strlen(URI_SCHEME) + 1, URI_SCHEME_FALLBACK ":");
    } else if (uri.startsWith(URI_SCHEME_FALLBACK "://", Qt::CaseInsensitive)) {
        uri.replace(0, std::strlen(URI_SCHEME_FALLBACK) + 3, URI_SCHEME_FALLBACK ":");
    }
    QUrl uriInstance(uri);
    return parseBitcoinURI(uriInstance, out);
}

QString formatBitcoinURI(const SendCoinsRecipient& info)
{
    QString ret = QString(URI_SCHEME ":%1").arg(info.address);
    int paramCount = 0;

    if (info.amount) {
        ret += QString("?amount=%1").arg(BitcoinUnits::format(BitcoinUnits::PIV, info.amount, false, BitcoinUnits::separatorNever));
        paramCount++;
    }

    if (!info.label.isEmpty()) {
        QString lbl(QUrl::toPercentEncoding(info.label));
        ret += QString("%1label=%2").arg(paramCount == 0 ? "?" : "&").arg(lbl);
        paramCount++;
    }

    if (!info.message.isEmpty()) {
        QString msg(QUrl::toPercentEncoding(info.message));
        ret += QString("%1message=%2").arg(paramCount == 0 ? "?" : "&").arg(msg);
        paramCount++;
    }

    return ret;
}

bool isDust(const QString& address, const CAmount& amount)
{
    CTxDestination dest = DecodeDestination(address.toStdString());
    CScript script = GetScriptForDestination(dest);
    CTxOut txOut(amount, script);
    return IsDust(txOut, dustRelayFee);
}

QString HtmlEscape(const QString& str, bool fMultiLine)
{
    QString escaped = str.toHtmlEscaped();
    escaped = escaped.replace(" ", "&nbsp;");
    if (fMultiLine) {
        escaped = escaped.replace("\n", "<br>\n");
    }
    return escaped;
}

QString HtmlEscape(const std::string& str, bool fMultiLine)
{
    return HtmlEscape(QString::fromStdString(str), fMultiLine);
}

void copyEntryData(QAbstractItemView* view, int column, int role)
{
    if (!view || !view->selectionModel())
        return;
    QModelIndexList selection = view->selectionModel()->selectedRows(column);

    if (!selection.isEmpty()) {
        // Copy first item
        setClipboard(selection.at(0).data(role).toString());
    }
}

QVariant getEntryData(QAbstractItemView *view, int column, int role)
{
    if (!view || !view->selectionModel())
        return QVariant();
    QModelIndexList selection = view->selectionModel()->selectedRows(column);

    if (!selection.isEmpty()) {
        // Return first item
        return (selection.at(0).data(role));
    }
    return QVariant();
}

QString getSaveFileName(QWidget* parent, const QString& caption, const QString& dir, const QString& filter, QString* selectedSuffixOut)
{
    QString selectedFilter;
    QString myDir;
    if (dir.isEmpty()) // Default to user documents location
    {
        myDir = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    }
    else
    {
        myDir = dir;
    }
    /* Directly convert path to native OS path separators */
    QString result = QDir::toNativeSeparators(QFileDialog::getSaveFileName(parent, caption, myDir, filter, &selectedFilter));

    /* Extract first suffix from filter pattern "Description (*.foo)" or "Description (*.foo *.bar ...) */
    QString selectedSuffix;
    {
        static const QRegularExpression filter_re(QStringLiteral(".* \\(\\*\\.(.*)[ \\)]"));
        const QRegularExpressionMatch match = filter_re.match(selectedFilter);
        if (match.hasMatch()) {
            selectedSuffix = match.captured(1);
        }
    }

    /* Add suffix if needed */
    QFileInfo info(result);
    if (!result.isEmpty()) {
        if (info.suffix().isEmpty() && !selectedSuffix.isEmpty()) {
            /* No suffix specified, add selected suffix */
            if (!result.endsWith("."))
                result.append(".");
            result.append(selectedSuffix);
        }
    }

    /* Return selected suffix if asked to */
    if (selectedSuffixOut) {
        *selectedSuffixOut = selectedSuffix;
    }
    return result;
}

QString getOpenFileName(QWidget* parent, const QString& caption, const QString& dir, const QString& filter, QString* selectedSuffixOut)
{
    QString selectedFilter;
    QString myDir;
    if (dir.isEmpty()) // Default to user documents location
    {
        myDir = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    }
    else
    {
        myDir = dir;
    }
    /* Directly convert path to native OS path separators */
    QString result = QDir::toNativeSeparators(QFileDialog::getOpenFileName(parent, caption, myDir, filter, &selectedFilter));

    if (selectedSuffixOut) {
        /* Extract first suffix from filter pattern "Description (*.foo)" or "Description (*.foo *.bar ...) */
        QString selectedSuffix;
        {
            static const QRegularExpression filter_re(QStringLiteral(".* \\(\\*\\.(.*)[ \\)]"));
            const QRegularExpressionMatch match = filter_re.match(selectedFilter);
            if (match.hasMatch()) {
                selectedSuffix = match.captured(1);
            }
        }
        *selectedSuffixOut = selectedSuffix;
    }
    return result;
}

Qt::ConnectionType blockingGUIThreadConnection()
{
    if (QThread::currentThread() != qApp->thread()) {
        return Qt::BlockingQueuedConnection;
    } else {
        return Qt::DirectConnection;
    }
}

bool checkPoint(const QPoint& p, const QWidget* w)
{
    QWidget* atW = QApplication::widgetAt(w->mapToGlobal(p));
    if (!atW) return false;
    return atW->window() == w;
}

bool isObscured(QWidget* w)
{
    return !(checkPoint(QPoint(0, 0), w) && checkPoint(QPoint(w->width() - 1, 0), w) && checkPoint(QPoint(0, w->height() - 1), w) && checkPoint(QPoint(w->width() - 1, w->height() - 1), w) && checkPoint(QPoint(w->width() / 2, w->height() / 2), w));
}

void bringToFront(QWidget* w)
{
#ifdef Q_OS_MAC
    ForceActivation();
#endif

    if (w) {
        // activateWindow() (sometimes) helps with keyboard focus on Windows
        // Clear only the minimized flag so a maximized wallet stays maximized.
        if (w->isMinimized())
            w->setWindowState(w->windowState() & ~Qt::WindowMinimized);
        w->show();
        w->raise();
        w->activateWindow();
    }
}

/* Open file with the associated application */
bool openFile(fs::path path, bool isTextFile)
{
    bool ret = false;
    if (fs::exists(path)) {
        ret = QDesktopServices::openUrl(QUrl::fromLocalFile(boostPathToQString(path)));
#ifdef Q_OS_MAC
        // Workaround for macOS-specific behavior; see btc@15409.
        if (isTextFile && !ret) {
            ret = QProcess::startDetached("/usr/bin/open", QStringList{"-t", boostPathToQString(path)});
        }
#endif
    }
    return ret;
}

bool openDebugLogfile()
{
    return openFile(GetDataDir() / "debug.log", true);
}

bool openConfigfile()
{
    return openFile(GetConfigFile(gArgs.GetArg("-conf", PIVX_CONF_FILENAME)), true);
}

bool openMNConfigfile()
{
    return openFile(GetMasternodeConfigFile(), true);
}

bool showBackups()
{
    return openFile(GetDataDir() / "backups", false);
}

ToolTipToRichTextFilter::ToolTipToRichTextFilter(int size_threshold, QObject* parent) : QObject(parent),
                                                                                        size_threshold(size_threshold)
{
}

bool ToolTipToRichTextFilter::eventFilter(QObject* obj, QEvent* evt)
{
    if (evt->type() == QEvent::ToolTipChange) {
        QWidget* widget = static_cast<QWidget*>(obj);
        QString tooltip = widget->toolTip();
        if (tooltip.size() > size_threshold && !tooltip.startsWith("<qt")) {
            // Escape the current message as HTML and replace \n by <br> if it's not rich text
            if (!Qt::mightBeRichText(tooltip))
                tooltip = HtmlEscape(tooltip, true);
            // Envelop with <qt></qt> to make sure Qt detects every tooltip as rich text
            // and style='white-space:pre' to preserve line composition
            tooltip = "<qt style='white-space:pre'>" + tooltip + "</qt>";
            widget->setToolTip(tooltip);
            return true;
        }
    }
    return QObject::eventFilter(obj, evt);
}

#if defined(Q_OS_LINUX) || defined(Q_OS_WIN)
static QString startupArguments()
{
    const auto chain = gArgs.GetChainName();
    return QStringLiteral("-min -testnet=%1 -regtest=%2")
        .arg(chain == CBaseChainParams::TESTNET ? 1 : 0)
        .arg(chain == CBaseChainParams::REGTEST ? 1 : 0);
}
#endif

#ifdef WIN32
static QString StartupShortcutPath()
{
    QString name = QStringLiteral(QAPP_ORG_NAME);
    const auto chain = gArgs.GetChainName();
    if (chain == CBaseChainParams::TESTNET)
        name += " (testnet)";
    else if (chain == CBaseChainParams::REGTEST)
        name += " (regtest)";
    return QDir(QString::fromStdWString(GetSpecialFolderPath(CSIDL_STARTUP).wstring())).filePath(name + ".lnk");
}

bool GetStartOnSystemStartup()
{
    return QFileInfo::exists(StartupShortcutPath());
}

bool SetStartOnSystemStartup(bool fAutoStart)
{
    const QString shortcut = StartupShortcutPath();
    if (!fAutoStart)
        return !QFileInfo::exists(shortcut) || QFile::remove(shortcut);

    const auto executable = QDir::toNativeSeparators(QCoreApplication::applicationFilePath());
    const auto directory = QDir::toNativeSeparators(QCoreApplication::applicationDirPath());
    QString args = startupArguments();
    if (gArgs.IsArgSet("-datadir")) {
        const auto dataDir = QDir::toNativeSeparators(QString::fromStdWString(GetDataDir(false).wstring()));
        args += QStringLiteral(" \"-datadir=%1\"").arg(dataDir);
    }

    const HRESULT init = CoInitialize(nullptr);
    if (FAILED(init) && init != RPC_E_CHANGED_MODE)
        return false;
    IShellLinkW* link = nullptr;
    HRESULT result = CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER,
                                      IID_IShellLinkW, reinterpret_cast<void**>(&link));
    if (SUCCEEDED(result)) {
        result = link->SetPath(executable.toStdWString().c_str());
        if (SUCCEEDED(result)) result = link->SetWorkingDirectory(directory.toStdWString().c_str());
        if (SUCCEEDED(result)) result = link->SetShowCmd(SW_SHOWMINNOACTIVE);
        if (SUCCEEDED(result)) result = link->SetArguments(args.toStdWString().c_str());
        IPersistFile* file = nullptr;
        if (SUCCEEDED(result)) result = link->QueryInterface(IID_IPersistFile, reinterpret_cast<void**>(&file));
        if (SUCCEEDED(result)) {
            result = file->Save(QDir::toNativeSeparators(shortcut).toStdWString().c_str(), TRUE);
            file->Release();
        }
        link->Release();
    }
    if (SUCCEEDED(init)) CoUninitialize();
    return SUCCEEDED(result);
}

#elif defined(Q_OS_LINUX)
static QDir autostartDir()
{
    return QDir(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + "/autostart");
}

static QString autostartName()
{
    const auto chain = gArgs.GetChainName();
    QString name = QStringLiteral(QAPP_ORG_NAME);
    if (chain == CBaseChainParams::TESTNET) name += " (testnet)";
    if (chain == CBaseChainParams::REGTEST) name += " (regtest)";
    return name;
}

static QString autostartPath()
{
    const auto chain = gArgs.GetChainName();
    QString id = QStringLiteral(URI_SCHEME);
    if (chain == CBaseChainParams::TESTNET) id += "-testnet";
    if (chain == CBaseChainParams::REGTEST) id += "-regtest";
    return autostartDir().filePath(id + ".desktop");
}

// Older clients shared pivx.desktop across wallets and networks. Only migrate
// a launcher with our exact name and the command written by that client.
static QString legacyAutostartPath()
{
    const QString path = autostartDir().filePath("pivx.desktop");
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) return {};
    const auto lines = file.readAll().split('\n');
    if (!lines.contains("Name=" + autostartName().toUtf8())) return {};
    for (const auto& line : lines) {
        if (line.startsWith("Exec=") && line.endsWith("/" URI_SCHEME "-qt " + startupArguments().toUtf8()))
            return path;
    }
    return {};
}

bool GetStartOnSystemStartup()
{
    QString path = autostartPath();
    if (!QFileInfo::exists(path)) path = legacyAutostartPath();
    if (path.isEmpty()) return false;
    QSettings entry(path, QSettings::IniFormat);
    entry.beginGroup("Desktop Entry");
    return !entry.value("Hidden", false).toBool() && !entry.value("Exec").toString().isEmpty();
}

static QString desktopArgument(QString value)
{
    // Exec quoting is parsed after desktop-entry string escapes. Percent
    // signs have a separate meaning as field codes, even in a quoted path.
    value.replace('%', "%%");
    value.replace('\\', "\\\\");
    for (const auto ch : QStringLiteral("\"`$"))
        value.replace(ch, QStringLiteral("\\") + ch);
    value.replace('\\', "\\\\");
    return '"' + value + '"';
}

bool SetStartOnSystemStartup(bool fAutoStart)
{
    const QString path = autostartPath();
    const QString legacy = legacyAutostartPath();
    if (!fAutoStart) {
        if (QFileInfo::exists(path) && !QFile::remove(path)) return false;
    } else {
        const QString executable = QCoreApplication::applicationFilePath();
        if (executable.isEmpty() || !autostartDir().mkpath(".")) return false;
        QString command = desktopArgument(executable) + " " + startupArguments();
        if (gArgs.IsArgSet("-datadir"))
            command += " " + desktopArgument("-datadir=" + boostPathToQString(GetDataDir(false)));
        if (command.contains('\n') || command.contains('\r')) return false;
        const QByteArray contents = ("[Desktop Entry]\nType=Application\nName=" + autostartName() +
                                     "\nExec=" + command + "\nTerminal=false\nHidden=false\n").toUtf8();
        QSaveFile file(path);
        if (!file.open(QIODevice::WriteOnly) || file.write(contents) != contents.size() || !file.commit())
            return false;
    }
    return legacy.isEmpty() || QFile::remove(legacy);
}

#else

bool GetStartOnSystemStartup()
{
    return false;
}
bool SetStartOnSystemStartup(bool fAutoStart) { return false; }

#endif

void saveWindowGeometry(const QString& strSetting, QWidget* parent)
{
    QSettings settings;
    settings.setValue(strSetting + "Pos", parent->pos());
    settings.setValue(strSetting + "Size", parent->size());
}

void restoreWindowGeometry(const QString& strSetting, const QSize& defaultSize, QWidget* parent)
{
    QSettings settings;
    QPoint pos = settings.value(strSetting + "Pos").toPoint();
    QSize size = settings.value(strSetting + "Size", defaultSize).toSize();

    if (!pos.x() && !pos.y()) {
        QRect screen = QGuiApplication::primaryScreen()->geometry();
        pos.setX((screen.width() - size.width()) / 2);
        pos.setY((screen.height() - size.height()) / 2);
    }

    parent->resize(size);
    parent->move(pos);
}

// Check whether a theme is not built-in
bool isExternal(QString theme)
{
    if (theme.isEmpty())
        return false;

    return theme != QLatin1String("default") && theme != QLatin1String("default-dark");
}

// Open CSS when configured
QString loadStyleSheet()
{
    QString styleSheet;
    QSettings settings;
    QString cssName;
    QString theme = settings.value("theme", "").toString();

    if (isExternal(theme)) {
        // External CSS
        settings.setValue("fCSSexternal", true);
        fs::path pathAddr = GetDataDir() / "themes/";
        cssName = pathAddr.string().c_str() + theme + "/css/theme.css";
    } else {
        // Built-in CSS
        settings.setValue("fCSSexternal", false);
        if (!theme.isEmpty()) {
            cssName = QString(":/css/") + theme;
        } else {
            cssName = QString(":/css/default");
            settings.setValue("theme", "default");
        }
    }

    QFile qFile(cssName);
    if (qFile.open(QFile::ReadOnly)) {
        styleSheet = QLatin1String(qFile.readAll());
    }

    return styleSheet;
}

void setClipboard(const QString& str)
{
    QApplication::clipboard()->setText(str, QClipboard::Clipboard);
    QApplication::clipboard()->setText(str, QClipboard::Selection);
}

fs::path qstringToBoostPath(const QString& path)
{
    return fs::path(path.toStdString());
}

QString boostPathToQString(const fs::path& path)
{
    return QString::fromStdString(path.string());
}

QString formatDurationStr(int secs)
{
    QStringList strList;
    int days = secs / 86400;
    int hours = (secs % 86400) / 3600;
    int mins = (secs % 3600) / 60;
    int seconds = secs % 60;

    if (days)
        strList.append(QString(QObject::tr("%1 d")).arg(days));
    if (hours)
        strList.append(QString(QObject::tr("%1 h")).arg(hours));
    if (mins)
        strList.append(QString(QObject::tr("%1 m")).arg(mins));
    if (seconds || (!days && !hours && !mins))
        strList.append(QString(QObject::tr("%1 s")).arg(seconds));

    return strList.join(" ");
}

QString formatServicesStr(quint64 mask)
{
    QStringList strList;

    // Just scan the last 8 bits for now.
    for (int i = 0; i < 8; i++) {
        uint64_t check = 1 << i;
        if (mask & check) {
            switch (check) {
            case NODE_NETWORK:
                strList.append(QObject::tr("NETWORK"));
                break;
            case NODE_BLOOM:
            case NODE_BLOOM_WITHOUT_MN:
                strList.append(QObject::tr("BLOOM"));
                break;
            default:
                strList.append(QString("%1[%2]").arg(QObject::tr("UNKNOWN")).arg(check));
            }
        }
    }

    if (strList.size())
        return strList.join(" & ");
    else
        return QObject::tr("None");
}

QString formatPingTime(double dPingTime)
{
    return dPingTime == 0 ? QObject::tr("N/A") : QString(QObject::tr("%1 ms")).arg(QString::number((int)(dPingTime * 1000), 10));
}

QString formatTimeOffset(int64_t nTimeOffset)
{
  return QString(QObject::tr("%1 s")).arg(QString::number((int)nTimeOffset, 10));
}

} // namespace GUIUtil
