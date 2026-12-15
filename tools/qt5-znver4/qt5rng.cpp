// Mode "bare": QRandomGenerator::system() only (every qCpuHasFeature on
// this path folds under -march=znver4, so CPU detection may never run).
// Mode "app": construct QCoreApplication first, then the same.
#include <QCoreApplication>
#include <QRandomGenerator>
#include <QString>
#include <cstdio>
#include <cstring>
extern Q_CORE_EXPORT QBasicAtomicInteger<quint64> qt_cpu_features[1];
int main(int argc, char **argv) {
    bool app = argc > 1 && !strcmp(argv[1], "app");
    QCoreApplication *a = nullptr;
    if (app) a = new QCoreApplication(argc, argv);
    quint32 buf[5];
    QRandomGenerator::system()->fillRange(buf, 5);   // 5 words: 2x RDSEED64 + RDSEED32 tail
    printf("mode=%s qt_cpu_features=0x%llx words:", app ? "app" : "bare",
           (unsigned long long)qt_cpu_features[0].loadRelaxed());
    for (auto w : buf) printf(" %08x", w);
    printf("\n");
    delete a;
}
