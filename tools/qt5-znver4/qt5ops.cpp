// Run common QtCore operations one by one; report the first that runs
// qDetectCpuFeatures (qt_cpu_features goes nonzero, or the process aborts).
#include <QtCore>
#include <cstdio>
extern Q_CORE_EXPORT QBasicAtomicInteger<quint64> qt_cpu_features[1];
static void step(const char *name) {
    printf("%-28s qt_cpu_features=0x%llx\n", name,
           (unsigned long long)qt_cpu_features[0].loadRelaxed());
    fflush(stdout);
}
int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);                     step("QCoreApplication");
    QString big = QString(4096, QLatin1Char('a'));
    QByteArray u = big.toUtf8();                           step("QString::toUtf8");
    QString back = QString::fromUtf8(u);                   step("QString::fromUtf8");
    QString l1 = QString::fromLatin1(u);                   step("QString::fromLatin1");
    volatile int i = big.indexOf(QLatin1Char('b'));        step("QString::indexOf");
    volatile bool eq = (back == l1);                       step("QString::operator==");
    QUrl url(QStringLiteral("https://example.org/a/b?c=d")); 
    QString s = url.toString();                            step("QUrl::toString");
    auto env = QProcessEnvironment::systemEnvironment();   step("QProcessEnvironment");
    QSettings set(QStringLiteral("/tmp/x.ini"), QSettings::IniFormat);
    set.setValue(QStringLiteral("k"), 1); set.sync();       step("QSettings");
    QJsonDocument::fromJson("{\"a\":[1,2,3]}");            step("QJsonDocument::fromJson");
    QDateTime::currentDateTime().toString(Qt::ISODate);    step("QDateTime::toString");
    QDir::current().entryList();                           step("QDir::entryList");
    (void)i; (void)eq;
    return 0;
}
