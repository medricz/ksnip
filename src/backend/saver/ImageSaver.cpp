/*
 * Copyright (C) 2019 Damir Porobic <damir.porobic@gmx.com>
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

#include "ImageSaver.h"

// QImage misses some write errors, e.g. on a full disk, so this file remembers them
class ImageFile : public QFile
{
public:
	using QFile::QFile;

	bool seek(qint64 position) override
	{
		checkForError();
		auto isSuccessful = QFile::seek(position);
		mIsWritten = mIsWritten && isSuccessful;
		return isSuccessful;
	}

	bool closeAndCheck()
	{
		// Some errors only show up on closing the file, e.g. in a network folder
		close();
		checkForError();
		return mIsWritten;
	}

protected:
	qint64 writeData(const char *data, qint64 size) override
	{
		checkForError();
		auto writtenSize = QFile::writeData(data, size);
		mIsWritten = mIsWritten && writtenSize == size;
		return writtenSize;
	}

private:
	bool mIsWritten = true;

	// Seeking and writing reset an earlier error, e.g. from size(), which also writes the buffer
	void checkForError()
	{
		mIsWritten = mIsWritten && error() == NoError;
	}
};

ImageSaver::ImageSaver(const QSharedPointer<IConfig> &config) :
	mConfig(config)
{
}

bool ImageSaver::save(const QImage &image, const QString &path)
{
    ensurePathExists(path);
    auto fullPath = ensureFilenameHasFormat(path);

	ImageFile file(fullPath);
	auto isSuccessful = canWriteFormat(fullPath) && image.save(&file, nullptr, getSaveQuality()) && file.closeAndCheck();
	if (!isSuccessful) {
		qCritical("Unable to save file '%s'", qPrintable(fullPath));
	}

	return isSuccessful;
}

bool ImageSaver::canWriteFormat(const QString &path)
{
	// Asked without the file, because QImage::save() empties an existing file before it notices
	QBuffer buffer;
	return QImageWriter(&buffer, QFileInfo(path).suffix().toLatin1()).canWrite();
}

void ImageSaver::ensurePathExists(const QString &path)
{
	auto directory = PathHelper::extractParentDirectory(path);
	QDir dir(directory);
	if(!dir.exists()) {
		dir.mkpath(QLatin1String("."));
	}
}

QString ImageSaver::ensureFilenameHasFormat(const QString &path)
{
    auto format = PathHelper::extractFormat(path);
    if(format.isEmpty()) {
        return path + QLatin1String(".") + mConfig->saveFormat();
    }
    return path;
}

int ImageSaver::getSaveQuality()
{
	auto defaultQualityFactor = -1;
	return mConfig->saveQualityMode() == SaveQualityMode::Default ? defaultQualityFactor : mConfig->saveQualityFactor();
}
