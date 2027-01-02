/*
 * Copyright (C) 2026 Damir Porobic <https://github.com/damirporobic>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor,
 * Boston, MA 02110-1301, USA.
 */

#include "ImageSaverTests.h"

#include "src/backend/saver/ImageSaver.h"

#include "tests/utils/TestRunner.h"
#include "tests/mocks/backend/config/ConfigMock.h"

void ImageSaverTests::Save_Should_ReturnTrueAndStoreImage_When_ImageCanBeWritten()
{
	// arrange
	QTemporaryDir directory;
	auto path = directory.filePath(QLatin1String("image.png"));
	QImage image(10, 10, QImage::Format_RGB32);
	image.fill(Qt::red);
	auto configMock = QSharedPointer<ConfigMock>(new ConfigMock);
	ImageSaver imageSaver(configMock);

	EXPECT_CALL(*configMock, saveQualityMode()).WillRepeatedly(testing::Return(SaveQualityMode::Default));

	// act
	auto result = imageSaver.save(image, path);

	// assert
	QCOMPARE(result, true);
	QCOMPARE(QImage(path).convertToFormat(image.format()), image);
}

void ImageSaverTests::Save_Should_ReturnFalse_When_DiskIsFull()
{
	// arrange
	// Writing to this device always fails with "no space left"
	QString fullDevice(QLatin1String("/dev/full"));
	QTemporaryDir directory;
	auto path = directory.filePath(QLatin1String("image.png"));
	if (!QFile::exists(fullDevice) || !QFile::link(fullDevice, path)) {
		QSKIP("Needs /dev/full");
	}
	QImage image(10, 10, QImage::Format_RGB32);
	image.fill(Qt::red);
	auto configMock = QSharedPointer<ConfigMock>(new ConfigMock);
	ImageSaver imageSaver(configMock);

	EXPECT_CALL(*configMock, saveQualityMode()).WillRepeatedly(testing::Return(SaveQualityMode::Default));

	// act
	auto result = imageSaver.save(image, path);

	// assert
	QCOMPARE(result, false);
}

void ImageSaverTests::Save_Should_KeepExistingFile_When_FormatCannotBeWritten()
{
	// arrange
	QTemporaryDir directory;
	QFile file(directory.filePath(QLatin1String("image.unknown")));
	QVERIFY(file.open(QIODevice::ReadWrite));
	file.write("content");
	file.flush();
	QImage image(10, 10, QImage::Format_RGB32);
	image.fill(Qt::red);
	auto configMock = QSharedPointer<ConfigMock>(new ConfigMock);
	ImageSaver imageSaver(configMock);

	EXPECT_CALL(*configMock, saveQualityMode()).WillRepeatedly(testing::Return(SaveQualityMode::Default));

	// act
	auto result = imageSaver.save(image, file.fileName());

	// assert
	QCOMPARE(result, false);
	file.seek(0);
	QCOMPARE(file.readAll(), QByteArray("content"));
}

void ImageSaverTests::Save_Should_KeepExistingFile_When_ImageIsEmpty()
{
	// arrange
	QTemporaryDir directory;
	QFile file(directory.filePath(QLatin1String("image.png")));
	QVERIFY(file.open(QIODevice::ReadWrite));
	file.write("content");
	file.flush();
	auto configMock = QSharedPointer<ConfigMock>(new ConfigMock);
	ImageSaver imageSaver(configMock);

	EXPECT_CALL(*configMock, saveQualityMode()).WillRepeatedly(testing::Return(SaveQualityMode::Default));

	// act
	auto result = imageSaver.save(QImage(), file.fileName());

	// assert
	QCOMPARE(result, false);
	file.seek(0);
	QCOMPARE(file.readAll(), QByteArray("content"));
}

TEST_MAIN(ImageSaverTests)
