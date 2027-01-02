/*
 * Copyright (C) 2020 Damir Porobic <damir.porobic@gmx.com>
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

#include "FileUrlHelper.h"

QString FileUrlHelper::toPath(const QString &url)
{
	auto path = url;
	path.remove(filePrefix());

	auto fileUrl = QUrl(url);
	auto decodedPath = fileUrl.toLocalFile();

	if (!url.startsWith(QLatin1String("file://"), Qt::CaseInsensitive) || decodedPath.isEmpty()) {
		return path;
	}

	// Copied text ends up here too, and ksnip would freeze when trying to open it from a server that doesn't answer
	if (!fileUrl.host().isEmpty() || QDir::toNativeSeparators(decodedPath).startsWith(QLatin1String("\\\\"))) {
		return {};
	}

	// Some applications don't encode the URL, decoding file:///tmp/image #1.png would cut the name at the #
	if (fileUrl.hasFragment() || fileUrl.hasQuery()) {
		return path;
	}

	// A filename that isn't UTF-8 can't be decoded, and different names could end up as the same path
	auto urlBytes = QByteArray::fromPercentEncoding(fileUrl.toEncoded());
	return QString::fromUtf8(urlBytes).toUtf8() == urlBytes ? decodedPath : QString();
}

QString FileUrlHelper::toPath(const QMimeData *mimeData)
{
	auto urls = mimeData->urls();
	auto text = mimeData->text();
	auto isFile = urls.count() == 1 && urls.first().isLocalFile() && urls.first().host().isEmpty();

	// elementary Files copies a picture without a URL list, but with the path as text and this format
	auto isFileInText = mimeData->hasFormat(QLatin1String("x-special/gnome-copied-files")) && QFileInfo(text).isFile();

	// The text next to a picture can be something else than the path, e.g. the text of a spreadsheet cell
	if (mimeData->hasImage() && !isFile && !isFileInText) {
		return {};
	}

	auto path = toPath(isFile ? urls.first().toString() : text);
	auto literalPath = toLiteralPath(isFile ? QString::fromUtf8(mimeData->data(QLatin1String("text/uri-list"))).trimmed() : text);

	if (path.isEmpty()) {
		return {};
	}

	if (!mimeData->hasImage()) {
		return QFileInfo::exists(path) || !QFileInfo::exists(literalPath) ? path : literalPath;
	}

	// Some applications don't encode the URL, so it can mean another file. Saving the picture could overwrite the wrong one
	auto isOtherFile = QFileInfo::exists(literalPath) && QFileInfo(literalPath) != QFileInfo(path);
	auto isSameInText = text.isEmpty() || QFileInfo(toPath(text)) == QFileInfo(path);

	return isSameInText && !isOtherFile ? path : QString();
}

QUrl FileUrlHelper::toUrl(const QString &path)
{
	QFileInfo file(path);
	auto folder = file.absolutePath();

	// Other applications shorten link/../image.png to image.png, which can be another file
	if (file.path().split(QLatin1Char('/')).contains(QLatin1String(".."))) {
		folder = file.dir().canonicalPath();
	}

	// A folder name that isn't UTF-8 gets a replacement character here, and then it can be the name of another folder
	auto isOtherFolder = folder != file.path() && folder.contains(QChar::ReplacementCharacter);

	if (path.isEmpty() || folder.isEmpty() || isOtherFolder) {
		return {};
	}

	return QUrl::fromLocalFile(QDir::cleanPath(folder + QLatin1Char('/') + file.fileName()));
}

QString FileUrlHelper::toFileUrl(const QString &path)
{
	return filePrefix() + path;
}

QString FileUrlHelper::toLiteralPath(const QString &url)
{
	if (!url.startsWith(QLatin1String("file:/"), Qt::CaseInsensitive)) {
		return url;
	}

	// file:/image.png is the same as file:///image.png
	auto hasServerPart = url.startsWith(QLatin1String("file://"), Qt::CaseInsensitive);
	return url.mid(filePrefix().length() - (hasServerPart ? 0 : 2));
}

QString FileUrlHelper::filePrefix()
{
#if defined(__APPLE__)
	return QLatin1String("file://");
#endif

#if defined(UNIX_X11)
	return QLatin1String("file://");
#endif

#if  defined(_WIN32)
	return QLatin1String("file:///");
#endif
}
