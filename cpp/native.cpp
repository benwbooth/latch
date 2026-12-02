#include "native_helpers.h"
#include "global_menu.h"

#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QMimeData>
#include <QtCore/QProcessEnvironment>
#include <QtCore/QUrl>
#include <QtCore/QUrlQuery>
#include <QtGui/QClipboard>
#include <QtGui/QKeyEvent>
#include <QtGui/QKeySequence>
#include <QtGui/QFontDatabase>
#include <QtGui/QGuiApplication>
#include <QtGui/QIcon>
#include <QtGui/QPainter>
#include <QtGui/QWindow>
#include <QtQml/QQmlApplicationEngine>
#include <QtQml/qqml.h>
#include <QtQuick/QQuickImageProvider>
#include <QtQuick/QQuickWindow>
#include <algorithm>

namespace {

class IconProvider : public QQuickImageProvider {
public:
    IconProvider()
        : QQuickImageProvider(QQuickImageProvider::Image,
                              QQuickImageProvider::ForceAsynchronousImageLoading) {}

    QImage requestImage(const QString& id, QSize* size, const QSize& req) override
    {
        const int s = qMax(16, qMax(req.width(), req.height()));
        QString key = id;
        QColor tint;
        const int q = key.lastIndexOf(QLatin1Char('?'));
        if (q >= 0) {
            const QUrlQuery query(key.mid(q + 1));
            if (query.hasQueryItem(QStringLiteral("tint")))
                tint = QColor(QLatin1Char('#') + query.queryItemValue(QStringLiteral("tint")));
            key.truncate(q);
        }
        QIcon icon;
        for (const QString& n :
             QUrl::fromPercentEncoding(key.toUtf8()).split(QLatin1Char('|'), Qt::SkipEmptyParts)) {
            if (QIcon::hasThemeIcon(n)) {
                icon = QIcon::fromTheme(n);
                break;
            }
        }
        QImage img(s, s, QImage::Format_ARGB32_Premultiplied);
        img.fill(Qt::transparent);
        if (!icon.isNull()) {
            QPainter p(&img);
            icon.paint(&p, QRect(0, 0, s, s));
            if (tint.isValid() && tint.alpha() > 0) {
                p.setCompositionMode(QPainter::CompositionMode_SourceIn);
                p.fillRect(img.rect(), tint);
            }
        }
        if (size) *size = img.size();
        return img;
    }
};

bool themeExists(const QString& name)
{
    for (const QString& d : QIcon::themeSearchPaths())
        if (QFile::exists(d + QLatin1Char('/') + name + QStringLiteral("/index.theme")))
            return true;
    return false;
}

void restoreLaunchEnv()
{
    const QStringList keys = QProcessEnvironment::systemEnvironment().keys();
    for (const QString& k : keys) {
        if (!k.startsWith(QLatin1String("__APP_ORIG_"))) continue;
        const QByteArray key = k.toLocal8Bit();
        const QByteArray name = k.mid(11).toLocal8Bit();
        const QByteArray v = qgetenv(key.constData());
        if (v.startsWith('='))
            qputenv(name.constData(), v.mid(1));
        else
            qunsetenv(name.constData());
        qunsetenv(key.constData());
    }
}

// Every Latch copy carries the password-manager hint, so clipboard history
// (Hearth, cliphist, Klipper) never keeps usernames, passwords or anything
// else from the vault. Qt's own Ctrl+C / Ctrl+X in text fields copy plain
// text, so this filter does those copies itself. A field that handles its
// own copy key sets `property bool ownsCopyKey: true` (the password and notes
// views, which copy through Latch with auto-clear).
class HintedCopyFilter : public QObject {
public:
    using QObject::QObject;

protected:
    bool eventFilter(QObject* watched, QEvent* event) override
    {
        if (event->type() != QEvent::KeyPress) return false;
        QObject* item = QGuiApplication::focusObject();
        if (!item || watched != item) return false;
        auto* key = static_cast<QKeyEvent*>(event);
        const bool copy = key->matches(QKeySequence::Copy);
        const bool cut = key->matches(QKeySequence::Cut);
        if (!copy && !cut) return false;
        const QMetaObject* meta = item->metaObject();
        if (meta->indexOfProperty("selectedText") < 0 || meta->indexOfProperty("selectionStart") < 0)
            return false;
        if (item->property("ownsCopyKey").toBool()) return false;
        // Qt never copies from a masked field: leave those alone.
        if (meta->indexOfProperty("echoMode") >= 0 && item->property("echoMode").toInt() != 0)
            return false;
        const QString text = item->property("selectedText").toString();
        if (text.isEmpty()) return false;
        latch_copy_text(text, true);
        if (cut && !item->property("readOnly").toBool()) {
            QMetaObject::invokeMethod(item, "remove",
                                      Q_ARG(int, item->property("selectionStart").toInt()),
                                      Q_ARG(int, item->property("selectionEnd").toInt()));
        }
        return true;
    }
};

}  // namespace

void latch_create_app()
{
    QQuickWindow::setTextRenderType(QQuickWindow::NativeTextRendering);
    static int argc = 1;
    static char name[] = "latch";
    static char* argv[] = { name, nullptr };
    new QGuiApplication(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("latch"));
    QGuiApplication::setApplicationDisplayName(QStringLiteral("Latch"));
    QGuiApplication::setApplicationVersion(QStringLiteral(LATCH_VERSION));
    QGuiApplication::setOrganizationName(QStringLiteral("latch"));
    QGuiApplication::setDesktopFileName(QStringLiteral("latch"));
    QGuiApplication::setQuitOnLastWindowClosed(false);
    qApp->installEventFilter(new HintedCopyFilter(qApp));

    QGuiApplication::setWindowIcon(QIcon(QStringLiteral(":/latch/icon.svg")));

    const QString fontDir = QString::fromLocal8Bit(qgetenv("LATCH_FONT_DIR"));
    if (!fontDir.isEmpty()) {
        const QFileInfoList files =
            QDir(fontDir).entryInfoList({ QStringLiteral("Inter*.tt*") }, QDir::Files);
        for (const QFileInfo& f : files)
            QFontDatabase::addApplicationFont(f.absoluteFilePath());
    }

    QStringList paths = QIcon::themeSearchPaths();
    const QString home = QString::fromLocal8Bit(qgetenv("HOME"));
    QString dataHome = QString::fromLocal8Bit(qgetenv("XDG_DATA_HOME"));
    if (dataHome.isEmpty()) dataHome = home + QStringLiteral("/.local/share");
    QStringList want { dataHome + QStringLiteral("/icons"), home + QStringLiteral("/.icons") };
    QString dirs = QString::fromLocal8Bit(qgetenv("XDG_DATA_DIRS"));
    if (dirs.isEmpty()) dirs = QStringLiteral("/usr/local/share:/usr/share");
    for (const QString& d : dirs.split(QLatin1Char(':'), Qt::SkipEmptyParts))
        want << d + QStringLiteral("/icons");
    want << QStringLiteral("/run/current-system/sw/share/icons")
         << home + QStringLiteral("/.nix-profile/share/icons");
    for (const QString& w : want)
        if (!paths.contains(w) && QFile::exists(w)) paths << w;
    QIcon::setThemeSearchPaths(paths);
    latch_set_icon_theme(true);
}

void latch_set_icon_theme(bool dark)
{
    static const QString desktop = QIcon::themeName();
    if (!desktop.isEmpty() && desktop != QLatin1String("hicolor")) return;
    const QStringList tries =
        dark ? QStringList { QStringLiteral("WhiteSur-dark"), QStringLiteral("breeze-dark"),
                             QStringLiteral("Adwaita") }
             : QStringList { QStringLiteral("WhiteSur"), QStringLiteral("breeze"),
                             QStringLiteral("Adwaita") };
    for (const QString& t : tries) {
        if (themeExists(t)) {
            QIcon::setThemeName(t);
            break;
        }
    }
    QIcon::setFallbackThemeName(QStringLiteral("hicolor"));
}

int latch_run(const QString& url, const QString& importPath)
{
    qmlRegisterType<GlobalMenuBar>("GlobalMenu", 1, 0, "GlobalMenuBar");
    auto* engine = new QQmlApplicationEngine;
    engine->addImageProvider(QStringLiteral("icon"), new IconProvider);
    if (!importPath.isEmpty()) engine->addImportPath(importPath);
    engine->load(QUrl(url));
    if (engine->rootObjects().isEmpty()) return 1;
    restoreLaunchEnv();
    return QGuiApplication::exec();
}

void latch_grab_windows(const QString& path)
{
    int n = 0;
    QList<QQuickWindow*> wins;
    for (QWindow* w : QGuiApplication::topLevelWindows())
        if (auto* q = qobject_cast<QQuickWindow*>(w); q && q->isVisible()) wins << q;
    std::stable_sort(wins.begin(), wins.end(), [](QQuickWindow* a, QQuickWindow* b) {
        return a->width() * a->height() > b->width() * b->height();
    });
    for (QQuickWindow* q : wins) {
        QString out = path;
        if (n > 0) out.replace(QStringLiteral(".png"), QStringLiteral("-%1.png").arg(n));
        q->grabWindow().save(out);
        n++;
    }
}

void latch_copy_text(const QString& text, bool is_secret)
{
    // `is_secret` only decides auto-clear (in Rust): everything Latch copies
    // comes from the vault, so all of it stays out of clipboard history.
    Q_UNUSED(is_secret);
    auto* cb = QGuiApplication::clipboard();
    if (!cb) return;
    auto* mime = new QMimeData;
    mime->setText(text);
    // Standard freedesktop / KDE / Hearth clipboard-history exclusion hint
    // so cliphist, hearth-clipboard, and Klipper never keep it.
    mime->setData(QStringLiteral("x-kde-passwordManagerHint"), QByteArrayLiteral("secret"));
    cb->setMimeData(mime);
}

void latch_clear_clipboard_if_matches(const QString& expected)
{
    auto* cb = QGuiApplication::clipboard();
    if (!cb) return;
    if (cb->text() == expected) {
        cb->clear();
    }
}

void latch_quit()
{
    // Use exit(0) rather than quit(): QGuiApplication::quit() posts QEvent::Quit,
    // which sends QCloseEvent to top-level windows and gets cancelled by Main.qml's
    // close-to-tray onClosing handler (`close.accepted = false`).
    QCoreApplication::exit(0);
}
