/*
 * Copyright (C) 2026 medricz <https://github.com/medricz>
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

#include "FileUrlHelperTests.h"

#include "src/common/helper/FileUrlHelper.h"

#include "tests/utils/TestRunner.h"

void FileUrlHelperTests::ToPath_Should_ReturnDecodedPath_When_UrlIsEncoded()
{
	// arrange
	auto path = QDir::temp().filePath(QStringLiteral("50% #1.png"));

	// act
	auto result = FileUrlHelper::toPath(QString::fromLatin1(QUrl::fromLocalFile(path).toEncoded()));

	// assert
	QCOMPARE(result, path);
}

void FileUrlHelperTests::ToPath_Should_ReturnPathAsIs_When_UrlIsNotEncoded()
{
	// arrange
	auto path = QDir::temp().filePath(QStringLiteral("image.png#2.png"));

	// act
	auto result = FileUrlHelper::toPath(FileUrlHelper::toFileUrl(path));

	// assert
	QCOMPARE(result, path);
}

void FileUrlHelperTests::ToPath_Should_ReturnPathAsIs_When_FilenameLooksLikeUrl()
{
	// arrange
	auto path = QStringLiteral("file:image.png");

	// act
	auto result = FileUrlHelper::toPath(path);

	// assert
	QCOMPARE(result, path);
}

void FileUrlHelperTests::ToPath_Should_ReturnNoPath_When_FileIsOnServer()
{
	// arrange
	auto encodedUrl = QStringLiteral("file://server/share/50%25.png");
	auto notEncodedUrl = QStringLiteral("file://server/share/#1.png");

	// act & assert
	QVERIFY(FileUrlHelper::toPath(encodedUrl).isNull());
	QVERIFY(FileUrlHelper::toPath(notEncodedUrl).isNull());
}

void FileUrlHelperTests::ToPath_Should_ReturnNoPath_When_FilenameIsNotUtf8()
{
	// arrange
	auto path = QDir::temp().filePath(QStringLiteral("M%FCller.png"));

	// act
	auto result = FileUrlHelper::toPath(FileUrlHelper::toFileUrl(path));

	// assert
	QVERIFY(result.isNull());
}

void FileUrlHelperTests::ToPath_Should_ReturnDecodedPath_When_FilenameHasReplacementCharacter()
{
	// arrange
	auto path = QDir::temp().filePath(QString::fromUtf8("M\xEF\xBF\xBDller.png"));

	// act
	auto result = FileUrlHelper::toPath(FileUrlHelper::toUrl(path).toString(QUrl::FullyEncoded));

	// assert
	QCOMPARE(result, path);
}

void FileUrlHelperTests::ToPath_Should_ReturnPath_When_PictureHasUrl()
{
	// arrange
	QTemporaryDir folder;
	auto path = createFile(folder, QStringLiteral("a%20b #1.png"));
	auto url = QUrl::fromLocalFile(path);

	for (const auto &text : { QString(), path, QString::fromLatin1(url.toEncoded()), url.toDisplayString() }) {
		QMimeData mimeData;
		mimeData.setImageData(QImage(1, 1, QImage::Format_RGB32));
		mimeData.setUrls({ url });
		if (!text.isEmpty()) {
			mimeData.setText(text);
		}

		// act
		auto result = FileUrlHelper::toPath(&mimeData);

		// assert
		QCOMPARE(result, path);
	}
}

void FileUrlHelperTests::ToPath_Should_ReturnPath_When_PictureWasCopiedAsFileWithoutUrl()
{
	// arrange
	QTemporaryDir folder;
	auto path = createFile(folder, QStringLiteral("image #1.png"));
	QMimeData mimeData;
	mimeData.setImageData(QImage(1, 1, QImage::Format_RGB32));
	mimeData.setText(path);
	mimeData.setData(QStringLiteral("x-special/gnome-copied-files"), "copy" + QUrl::fromLocalFile(path).toEncoded());

	// act
	auto result = FileUrlHelper::toPath(&mimeData);

	// assert
	QCOMPARE(result, path);
}

void FileUrlHelperTests::ToPath_Should_ReturnNoPath_When_PictureHasOnlyText()
{
	// arrange
	QTemporaryDir folder;
	QMimeData mimeData;
	mimeData.setImageData(QImage(1, 1, QImage::Format_RGB32));
	mimeData.setText(createFile(folder, QStringLiteral("image.png")));

	// act
	auto result = FileUrlHelper::toPath(&mimeData);

	// assert
	QVERIFY(result.isNull());
}

void FileUrlHelperTests::ToPath_Should_ReturnNoPath_When_UrlOfPictureCanMeanTwoFiles()
{
	// arrange
	QTemporaryDir folder;
	createFile(folder, QStringLiteral("a b.png"));
	auto url = FileUrlHelper::toFileUrl(createFile(folder, QStringLiteral("a%20b.png")));
	auto shortUrl = QString(url).replace(QLatin1String("file://"), QLatin1String("file:"));
	auto upperCaseUrl = QString(url).replace(QLatin1String("file:"), QLatin1String("FILE:"));

	for (const auto &notEncodedUrl : { url, shortUrl, upperCaseUrl }) {
		QMimeData mimeData;
		mimeData.setImageData(QImage(1, 1, QImage::Format_RGB32));
		mimeData.setData(QStringLiteral("text/uri-list"), notEncodedUrl.toUtf8());

		// act
		auto result = FileUrlHelper::toPath(&mimeData);

		// assert
		QVERIFY(result.isNull());
	}
}

void FileUrlHelperTests::ToPath_Should_ReturnNoPath_When_UrlAndTextOfPictureAreDifferentFiles()
{
	// arrange
	QTemporaryDir folder;
	auto path = createFile(folder, QStringLiteral("image.png"));
	auto otherPath = createFile(folder, QStringLiteral("other image.png"));
	auto otherUrl = QString::fromLatin1(QUrl::fromLocalFile(otherPath).toEncoded());
	auto shortUrl = QString(otherUrl).replace(QLatin1String("file://"), QLatin1String("file:"));

	for (const auto &text : { otherPath, otherUrl, shortUrl, QString(otherUrl + QLatin1String("\r\n")) }) {
		QMimeData mimeData;
		mimeData.setImageData(QImage(1, 1, QImage::Format_RGB32));
		mimeData.setUrls({ QUrl::fromLocalFile(path) });
		mimeData.setText(text);

		// act
		auto result = FileUrlHelper::toPath(&mimeData);

		// assert
		QVERIFY(result.isNull());
	}
}

void FileUrlHelperTests::ToPath_Should_ReturnExistingFile_When_UrlIsNotEncoded()
{
	// arrange
	QTemporaryDir folder;
	auto path = createFile(folder, QStringLiteral("a%20b.png"));
	QMimeData mimeData;
	mimeData.setText(FileUrlHelper::toFileUrl(path));

	// act
	auto result = FileUrlHelper::toPath(&mimeData);

	// assert
	QCOMPARE(result, path);
}

void FileUrlHelperTests::ToUrl_Should_ReturnEncodedUrl_When_PathHasSpecialCharacters()
{
	// arrange
	auto folder = QUrl::fromLocalFile(QDir::tempPath()).toEncoded();
	auto path = QDir::temp().filePath(QString::fromUtf8("\xD8\xB5 #1%20.png"));

	// act
	auto result = FileUrlHelper::toUrl(path);

	// assert
	QCOMPARE(result.toEncoded(), folder + QByteArray("/%D8%B5%20%231%2520.png"));
}

void FileUrlHelperTests::ToUrl_Should_ReturnAbsoluteUrl_When_PathIsRelative()
{
	// arrange
	QTemporaryDir folder(QDir::currentPath() + QLatin1String("/folder"));
	auto path = QFileInfo(folder.path()).fileName() + QLatin1String("/image.png");

	// act
	auto result = FileUrlHelper::toUrl(path);

	// assert
	QCOMPARE(result, QUrl::fromLocalFile(QDir::current().filePath(path)));
}

void FileUrlHelperTests::ToUrl_Should_ReturnUrlOfOpenedFile_When_PathGoesThroughLink()
{
#if defined(_WIN32)
	QSKIP("Links to folders need special rights on Windows");
#else
	// arrange
	QTemporaryDir folder;
	auto realFolder = QDir(folder.path()).canonicalPath() + QLatin1String("/real");
	QDir().mkpath(realFolder + QLatin1String("/sub"));
	QFile::link(realFolder + QLatin1String("/sub"), folder.filePath(QStringLiteral("link")));

	// act
	auto result = FileUrlHelper::toUrl(folder.filePath(QStringLiteral("link/../image.png")));

	// assert
	QCOMPARE(result, QUrl::fromLocalFile(realFolder + QLatin1String("/image.png")));
#endif
}

void FileUrlHelperTests::ToUrl_Should_ReturnNoUrl_When_PathIsEmpty()
{
	// act
	auto result = FileUrlHelper::toUrl(QString());

	// assert
	QVERIFY(result.isEmpty());
}

QString FileUrlHelperTests::createFile(const QTemporaryDir &folder, const QString &name)
{
	QFile file(folder.filePath(name));
	return file.open(QIODevice::WriteOnly) ? file.fileName() : QString();
}

TEST_MAIN(FileUrlHelperTests)
