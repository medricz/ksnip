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

ImageSaver::ImageSaver(const QSharedPointer<IConfig> &config) :
	mConfig(config)
{
}

bool ImageSaver::save(const QImage &image, const QString &path)
{
    ensurePathExists(path);
    auto fullPath = ensureFilenameHasFormat(path);

	// QImage misses some write errors, e.g. on a full disk, so the file is written here
	QBuffer buffer;
	auto format = PathHelper::extractFormat(fullPath).toLatin1();
	auto isSuccessful = image.save(&buffer, format.constData(), getSaveQuality()) && writeFile(fullPath, buffer.data());
	if (!isSuccessful) {
		qCritical("Unable to save file '%s'", qPrintable(fullPath));
	}

	return isSuccessful;
}

bool ImageSaver::writeFile(const QString &path, const QByteArray &data)
{
	QFile file(path);
	auto isWritten = file.open(QIODevice::WriteOnly) && file.write(data) == data.size();
	// Some errors only show up on closing the file, e.g. in a network folder
	file.close();
	return isWritten && file.error() == QFileDevice::NoError;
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
