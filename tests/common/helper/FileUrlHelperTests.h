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

#ifndef KSNIP_FILEURLHELPERTESTS_H
#define KSNIP_FILEURLHELPERTESTS_H

#include <QtTest>

class FileUrlHelperTests : public QObject
{
    Q_OBJECT
private slots:
    void ToPath_Should_ReturnDecodedPath_When_UrlIsEncoded();
    void ToPath_Should_ReturnPathAsIs_When_UrlIsNotEncoded();
    void ToPath_Should_ReturnPathAsIs_When_FilenameLooksLikeUrl();
    void ToPath_Should_ReturnNoPath_When_FileIsOnServer();
    void ToPath_Should_ReturnNoPath_When_FilenameIsNotUtf8();
    void ToPath_Should_ReturnDecodedPath_When_FilenameHasReplacementCharacter();
    void ToPath_Should_ReturnPath_When_PictureHasUrl();
    void ToPath_Should_ReturnPath_When_PictureWasCopiedAsFileWithoutUrl();
    void ToPath_Should_ReturnNoPath_When_PictureHasOnlyText();
    void ToPath_Should_ReturnNoPath_When_UrlOfPictureCanMeanTwoFiles();
    void ToPath_Should_ReturnNoPath_When_UrlAndTextOfPictureAreDifferentFiles();
    void ToPath_Should_ReturnExistingFile_When_UrlIsNotEncoded();
    void ToUrl_Should_ReturnEncodedUrl_When_PathHasSpecialCharacters();
    void ToUrl_Should_ReturnAbsoluteUrl_When_PathIsRelative();
    void ToUrl_Should_ReturnUrlOfOpenedFile_When_PathGoesThroughLink();
    void ToUrl_Should_ReturnNoUrl_When_PathIsEmpty();

private:
    static QString createFile(const QTemporaryDir &folder, const QString &name);
};

#endif //KSNIP_FILEURLHELPERTESTS_H
