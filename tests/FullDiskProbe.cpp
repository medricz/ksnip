// Saves images to a small full disk, once like before (QImage::save) and once with ImageSaver. Usage: FullDiskProbe FOLDER
#include <cstdio>
#include <sys/statvfs.h>

#include <QGuiApplication>
#include <QPainter>
#include <QRandomGenerator>

#include "src/backend/saver/ImageSaver.h"
#include "tests/mocks/backend/config/ConfigMock.h"

static void fillDisk(const QString &dir, qint64 leave)
{
	QFile file(dir + "/fill");
	file.open(QIODevice::WriteOnly | QIODevice::Unbuffered);
	QByteArray big(65536, 'x'), small(512, 'x');
	while (file.write(big) == big.size()) {}
	while (file.write(small) == small.size()) {}
	file.close();
	if (leave > 0) {
		file.resize(qMax<qint64>(0, file.size() - leave));
	}
}

int main(int argc, char **argv)
{
	testing::InitGoogleMock(&argc, argv);
	QGuiApplication app(argc, argv);
	QString dir = argv[1];
	auto config = QSharedPointer<ConfigMock>(new testing::NiceMock<ConfigMock>);
	ON_CALL(*config, saveQualityMode()).WillByDefault(testing::Return(SaveQualityMode::Default));
	ImageSaver saver(config);
	int wrongBefore = 0, wrongNow = 0, all = 0;

	struct Size { const char *name; int w, h, noise; };
	for (auto size : {Size{"small", 300, 200, 0}, Size{"window", 900, 600, 6}, Size{"screen", 1920, 1080, 20}}) {
		QImage image(size.w, size.h, QImage::Format_ARGB32_Premultiplied);
		image.fill(Qt::white);
		QPainter painter(&image);
		QRandomGenerator random(5);
		for (int i = 0; i < size.noise * 30; i++) {
			painter.fillRect(random.bounded(size.w), random.bounded(size.h), 40, 9, QColor(random.bounded(256), random.bounded(256), random.bounded(256)));
		}
		painter.end();

		for (auto format : {"png", "jpg", "tiff"}) {
			QBuffer expected;
			expected.open(QIODevice::WriteOnly);
			if (!image.save(&expected, format)) {
				continue;
			}
			for (int leave : {0, 8192, 100 * 1024 * 1024}) {
				for (bool replace : {false, true}) {
					QString line;
					for (bool now : {false, true}) {
						auto path = dir + "/image." + format;
						QFile::remove(dir + "/fill");
						QFile::remove(path);
						if (replace) {
							QFile old(path);
							old.open(QIODevice::WriteOnly);
							old.write(QByteArray(6000, 'o'));
						}
						if (leave < 1024 * 1024) {
							fillDisk(dir, leave);
						}
						bool result = now ? saver.save(image, path) : image.save(path, nullptr, -1);
						QFile file(path);
						file.open(QIODevice::ReadOnly);
						auto complete = file.readAll() == expected.data();
						bool wrong = result != complete;
						(now ? wrongNow : wrongBefore) += wrong;
						line += QString(" | %1: says %2, file %3%4").arg(now ? "branch" : "master", result ? "saved" : "failed", complete ? "complete" : QString::number(file.size()) + " bytes", wrong ? " WRONG" : "");
					}
					all++;
					printf("%-6s %-4s %8lld bytes, %s, %s%s\n", size.name, format, (long long) expected.size(), leave == 0 ? "full" : leave == 8192 ? "8 KB free" : "enough room", replace ? "replace" : "new", qPrintable(line));
				}
			}
		}
	}
	printf("%d saves each, wrong answers: master %d, branch %d\n", all, wrongBefore, wrongNow);
	return wrongNow > 0;
}
