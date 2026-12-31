// ============================================================
// 
// This file is a part of the eProDrums rock band project
// 
// Copyright (C) 2012 by Vissale Neang <fromtonrouge at gmail dot com>
// 
// This program is free software; you can redistribute it and/or
// modify it under the terms of the GNU General Public License as
// published by the Free Software Foundation; either version 2 of
// the License or (at your option) version 3 or any later version
// 
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
// 
// You should have received a copy of the GNU General Public License
// along with this program.  If not, see <http://www.gnu.org/licenses/>.
// 
// ============================================================ 
#pragma once

#include "Players.h"

#include <QtWidgets/QDialog>
#include <QtWidgets/QWidget>

class QButtonGroup;
class QLabel;
class QSlider;

/**
 * The part of a picture which is in the circle: the picture is dragged under the circle, and the wheel changes its size.
 */
class PictureCropView : public QWidget
{
	Q_OBJECT

signals:
	void signalChanged();

public:
	static const int ZOOM_STEPS = 100;

	explicit PictureCropView(QWidget* pParent=nullptr);

	void setPicture(const QImage& image, const QRectF& crop);
	const QImage& getImage() const {return _image;}

	/// See Players::Picture::crop
	QRectF getCrop() const;

	/// @param step From 0 for the biggest square of the picture to ZOOM_STEPS
	void setZoom(int step);
	int getZoom() const;

	virtual QSize sizeHint() const override {return QSize(560, 350);}

protected:
	void paintEvent(QPaintEvent*) override;
	void mousePressEvent(QMouseEvent* pEvent) override;
	void mouseMoveEvent(QMouseEvent* pEvent) override;
	void mouseReleaseEvent(QMouseEvent*) override;
	void wheelEvent(QWheelEvent* pEvent) override;
	void keyPressEvent(QKeyEvent* pEvent) override;

private:
	double getDiameter() const;	///< Of the circle, in the widget
	double getBiggest() const;	///< Biggest side of the square, in pixels of the picture
	double getSmallest() const;
	void move(const QPointF& center, double side);

private:
	QImage	_image;
	QPointF	_center;	///< Of the square, in pixels of the picture
	double	_side;
	QPointF	_last;		///< Of the mouse
};

/**
 * The user crops their own picture. The file which was chosen is not changed: a smaller copy is used, see Players::importPicture().
 */
class PictureCropDlg : public QDialog
{
	Q_OBJECT

public:
	/// @param picture Its file is empty until open() is called
	PictureCropDlg(const Players& players, const QString& name, const Players::Picture& picture, QWidget* pParent=nullptr);

	/// @return Error message, empty if this picture is displayed
	QString open(const QString& path);

	/// With the crop of the user
	Players::Picture getPicture() const;

	/// The user chooses a file. @return Empty if they cancel
	static std::function<QString(QWidget* pParent)> chooseFile;

private:
	void updateResult();

private:
	const Players&		_players;
	Players::Picture	_picture;
	PictureCropView*	_pView;
	QSlider*			_pSlider;
	QLabel*				_pLabels[4];
};

/**
 * The picture of a player: the first letter of the name, one of eProDrums, or their own one.
 */
class PictureDlg : public QDialog
{
	Q_OBJECT

public:
	PictureDlg(const Players& players, qint64 player, QWidget* pParent=nullptr);

	Players::Picture getPicture() const {return _picture;}

	/// The picture is only changed if the user accepts
	/// @param path File dropped on the picture: it is cropped at once
	static void edit(Players& rPlayers, qint64 player, QWidget* pParent, const QString& path=QString());

	/// The user crops their own picture, opened first if there is none
	void cropOwn();

private:
	void updateOwn();
	void select(const QString& key);

private:
	const Players&		_players;
	QString				_name;
	Players::Picture	_picture;
	QButtonGroup*		_pButtons;
};
