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
#include "PictureDlg.h"
#include "Theme.h"

#include <QtCore/QDir>
#include <QtCore/QSettings>
#include <QtCore/QStandardPaths>
#include <QtCore/QFileInfo>
#include <QtGui/QKeyEvent>
#include <QtGui/QMouseEvent>
#include <QtGui/QPainter>
#include <QtGui/QPainterPath>
#include <QtGui/QWheelEvent>
#include <QtWidgets/QAbstractButton>
#include <QtWidgets/QButtonGroup>
#include <QtWidgets/QDialogButtonBox>
#include <QtWidgets/QFileDialog>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QMessageBox>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QSlider>
#include <QtWidgets/QVBoxLayout>

#include <algorithm>
#include <cmath>

namespace
{
	const int COLUMNS(8);
	const int TILE(72);
	const int RING(6);
	const int RESULT_SIZES[] = {128, 48, 28, 22};
	const char* const KEY_DIRECTORY("PlayersPictureDir");

	/// A round picture, with a ring if it is the selected one
	class Tile : public QAbstractButton
	{
	public:
		Tile(const QString& key, const QPixmap& pixmap, QWidget* pParent):QAbstractButton(pParent), _pixmap(pixmap)
		{
			setObjectName("picture_"+key);
			setProperty("key", key);
			setCheckable(true);
			setFixedSize(TILE+2*RING, TILE+2*RING);
			setCursor(Qt::PointingHandCursor);
		}

		void setPixmap(const QPixmap& pixmap)
		{
			_pixmap = pixmap;
			update();
		}

	protected:
		void paintEvent(QPaintEvent*) override
		{
			QPainter painter(this);
			painter.setRenderHint(QPainter::Antialiasing);
			const QRectF circle(RING, RING, TILE, TILE);
			if (_pixmap.isNull())
			{
				painter.setPen(QPen(palette().color(QPalette::PlaceholderText), 2, Qt::DashLine));
				painter.setBrush(Qt::NoBrush);
				painter.drawEllipse(circle.adjusted(1, 1, -1, -1));
				painter.setPen(palette().color(QPalette::WindowText));
				painter.drawText(circle.adjusted(6, 6, -6, -6), Qt::AlignCenter|Qt::TextWordWrap, text());
			}
			else
			{
				painter.drawPixmap(QPointF(RING, RING), _pixmap);
			}
			if (isChecked() || hasFocus() || underMouse())
			{
				QColor color = palette().color(QPalette::Highlight);
				color.setAlpha(isChecked() ? 255 : 110);
				painter.setPen(QPen(color, 3));
				painter.setBrush(Qt::NoBrush);
				painter.drawEllipse(QRectF(rect()).adjusted(2, 2, -2, -2));
			}
		}

	private:
		QPixmap	_pixmap;
	};
}

// ----- PictureCropView

PictureCropView::PictureCropView(QWidget* pParent):QWidget(pParent),
	_side(1)
{
	setObjectName("viewCrop");
	setMinimumSize(320, 220);
	setCursor(Qt::OpenHandCursor);
	setFocusPolicy(Qt::StrongFocus);
}

double PictureCropView::getDiameter() const {return 0.8*std::min(width(), height());}
double PictureCropView::getBiggest() const {return std::max(1, std::min(_image.width(), _image.height()));}
double PictureCropView::getSmallest() const {return std::min(getBiggest(), std::max(24., getBiggest()/8));}

void PictureCropView::setPicture(const QImage& image, const QRectF& crop)
{
	_image = image;
	const QRectF pixels(crop.x()*image.width(), crop.y()*image.height(), crop.width()*image.width(), crop.height()*image.height());
	move(pixels.center(), pixels.width());
}

/// The square stays in the picture
void PictureCropView::move(const QPointF& center, double side)
{
	_side = std::clamp(side, getSmallest(), getBiggest());
	const double half = _side/2;
	_center = QPointF(std::clamp(center.x(), half, std::max(half, _image.width()-half)), std::clamp(center.y(), half, std::max(half, _image.height()-half)));
	update();
	emit signalChanged();
}

QRectF PictureCropView::getCrop() const
{
	if (_image.isNull())
	{
		return QRectF();
	}
	return QRectF((_center.x()-_side/2)/_image.width(), (_center.y()-_side/2)/_image.height(), _side/_image.width(), _side/_image.height());
}

/// Each step has the same effect for the eye
void PictureCropView::setZoom(int step)
{
	if (!_image.isNull())
	{
		move(_center, getBiggest()*std::pow(getSmallest()/getBiggest(), std::clamp(step, 0, int(ZOOM_STEPS))/double(ZOOM_STEPS)));
	}
}

int PictureCropView::getZoom() const
{
	const double range = std::log(getSmallest()/getBiggest());
	return range==0 ? 0 : int(std::lround(ZOOM_STEPS*std::log(_side/getBiggest())/range));
}

void PictureCropView::paintEvent(QPaintEvent*)
{
	QPainter painter(this);
	painter.fillRect(rect(), QColor(35, 35, 38));
	if (_image.isNull())
	{
		return;
	}
	painter.setRenderHint(QPainter::Antialiasing);
	painter.setRenderHint(QPainter::SmoothPixmapTransform);
	const double diameter = getDiameter();
	const double scale = diameter/_side;
	const QPointF middle = QRectF(rect()).center();
	painter.drawImage(QRectF(middle-_center*scale, QSizeF(_image.size())*scale), _image);
	QPainterPath shade;
	shade.addRect(rect());
	const QRectF circle(middle-QPointF(diameter, diameter)/2, QSizeF(diameter, diameter));
	shade.addEllipse(circle);
	painter.fillPath(shade, QColor(0, 0, 0, 150));
	painter.setPen(QPen(Qt::white, 2));
	painter.setBrush(Qt::NoBrush);
	painter.drawEllipse(circle);
}

void PictureCropView::mousePressEvent(QMouseEvent* pEvent)
{
	_last = pEvent->position();
	setCursor(Qt::ClosedHandCursor);
}

void PictureCropView::mouseMoveEvent(QMouseEvent* pEvent)
{
	if (pEvent->buttons()&Qt::LeftButton)
	{
		const QPointF delta = pEvent->position()-_last;
		_last = pEvent->position();
		move(_center-delta*_side/getDiameter(), _side);
	}
}

void PictureCropView::mouseReleaseEvent(QMouseEvent*) {setCursor(Qt::OpenHandCursor);}

void PictureCropView::wheelEvent(QWheelEvent* pEvent)
{
	if (pEvent->angleDelta().y()!=0)
	{
		setZoom(getZoom()+(pEvent->angleDelta().y()>0 ? 5 : -5));
	}
	pEvent->accept();
}

void PictureCropView::keyPressEvent(QKeyEvent* pEvent)
{
	const double step = _side/40;
	switch (pEvent->key())
	{
	case Qt::Key_Left: move(_center-QPointF(step, 0), _side); break;
	case Qt::Key_Right: move(_center+QPointF(step, 0), _side); break;
	case Qt::Key_Up: move(_center-QPointF(0, step), _side); break;
	case Qt::Key_Down: move(_center+QPointF(0, step), _side); break;
	default: QWidget::keyPressEvent(pEvent);
	}
}

// ----- PictureCropDlg

std::function<QString(QWidget*)> PictureCropDlg::chooseFile = [](QWidget* pParent)
{
	QSettings settings;
	const QString directory = settings.value(KEY_DIRECTORY, QStandardPaths::writableLocation(QStandardPaths::PicturesLocation)).toString();
	const QString path = QFileDialog::getOpenFileName(pParent, tr("My Picture"), directory, tr("Pictures (*.jpg *.jpeg *.png *.bmp *.gif *.webp *.heic *.heif)")+";;"+tr("All files (*)"));
	if (!path.isEmpty())
	{
		settings.setValue(KEY_DIRECTORY, QFileInfo(path).absolutePath());
	}
	return path;
};

PictureCropDlg::PictureCropDlg(const Players& players, const QString& name, const Players::Picture& picture, QWidget* pParent):QDialog(pParent),
	_players(players),
	_picture(picture),
	_pView(new PictureCropView(this)),
	_pSlider(new QSlider(Qt::Horizontal, this))
{
	setWindowTitle(tr("Picture of %1").arg(name));
	QGridLayout* pLayout = new QGridLayout(this);
	pLayout->setHorizontalSpacing(16);
	pLayout->setVerticalSpacing(12);
	pLayout->setColumnStretch(0, 1);
	pLayout->setRowStretch(0, 1);
	pLayout->addWidget(_pView, 0, 0);

	QVBoxLayout* pResult = new QVBoxLayout;
	QLabel* pTitle = new QLabel(tr("Result"), this);
	QFont font = pTitle->font();
	font.setBold(true);
	pTitle->setFont(font);
	pResult->addWidget(pTitle);
	QHBoxLayout* pSmall = new QHBoxLayout;
	for (size_t i=0; i<std::size(RESULT_SIZES); ++i)
	{
		_pLabels[i] = new QLabel(this);
		_pLabels[i]->setFixedSize(RESULT_SIZES[i], RESULT_SIZES[i]);
		if (i==0)
		{
			pResult->addWidget(_pLabels[i], 0, Qt::AlignHCenter);
		}
		else
		{
			pSmall->addWidget(_pLabels[i], 0, Qt::AlignCenter);
		}
	}
	pResult->addSpacing(10);
	pResult->addLayout(pSmall);
	pResult->addSpacing(16);
	QLabel* pHelp = new QLabel(tr("Drag the picture to move it. Use the wheel or the slider for its size."), this);
	pHelp->setWordWrap(true);
	pHelp->setFixedWidth(168);
	pHelp->setForegroundRole(QPalette::PlaceholderText);
	pResult->addWidget(pHelp);
	pResult->addStretch(1);
	pLayout->addLayout(pResult, 0, 1);

	QHBoxLayout* pTools = new QHBoxLayout;
	pTools->addWidget(new QLabel(tr("Size"), this));
	_pSlider->setObjectName("sliderCrop");
	_pSlider->setRange(0, PictureCropView::ZOOM_STEPS);
	pTools->addWidget(_pSlider, 1);
	QPushButton* pButtonOther = new QPushButton(tr("Other Picture..."), this);
	pButtonOther->setObjectName("buttonOtherPicture");
	pButtonOther->setAutoDefault(false);
	pTools->addWidget(pButtonOther);
	pLayout->addLayout(pTools, 1, 0);
	QDialogButtonBox* pButtons = new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel, this);
	pButtons->button(QDialogButtonBox::Ok)->setObjectName("buttonCropOk");
	pLayout->addWidget(pButtons, 1, 1);

	connect(pButtons, &QDialogButtonBox::accepted, this, &QDialog::accept);
	connect(pButtons, &QDialogButtonBox::rejected, this, &QDialog::reject);
	connect(_pSlider, &QSlider::valueChanged, _pView, &PictureCropView::setZoom);
	connect(_pView, &PictureCropView::signalChanged, this, &PictureCropDlg::updateResult);
	connect(pButtonOther, &QPushButton::clicked, this, [this]()
	{
		const QString path = chooseFile(this);
		const QString& error = path.isEmpty() ? QString() : open(path);
		if (!error.isEmpty())
		{
			QMessageBox::warning(this, windowTitle(), error);
		}
	});
	if (!_picture.file.isEmpty())
	{
		_pView->setPicture(_players.readPicture(_picture.file), _picture.crop);
	}
}

QString PictureCropDlg::open(const QString& path)
{
	QString file;
	const QString& error = _players.importPicture(path, file);
	if (error.isEmpty())
	{
		const QImage& image = _players.readPicture(file);
		_picture.file = file;
		_pView->setPicture(image, Players::getDefaultCrop(image.size()));
	}
	return error;
}

Players::Picture PictureCropDlg::getPicture() const
{
	Players::Picture picture = _picture;
	picture.key = Players::Picture::OWN;
	picture.crop = _pView->getCrop();
	return picture;
}

void PictureCropDlg::updateResult()
{
	for (size_t i=0; i<std::size(RESULT_SIZES); ++i)
	{
		_pLabels[i]->setPixmap(Players::createPixmap(_pView->getImage(), _pView->getCrop(), RESULT_SIZES[i], devicePixelRatioF()));
	}
	const QSignalBlocker blocker(_pSlider);
	_pSlider->setValue(_pView->getZoom());
}

// ----- PictureDlg

PictureDlg::PictureDlg(const Players& players, qint64 player, QWidget* pParent):QDialog(pParent),
	_players(players),
	_name(players.getName(player)),
	_pButtons(new QButtonGroup(this))
{
	if (const Players::Player* pPlayer = players.find(player))
	{
		_picture = pPlayer->picture;
	}
	setWindowTitle(tr("Picture of %1").arg(_name));
	QVBoxLayout* pLayout = new QVBoxLayout(this);
	QGridLayout* pGrid = new QGridLayout;
	pGrid->setSpacing(6);
	QStringList keys = QStringList() << Players::Picture::INITIAL;
	keys << Players::getPictureKeys() << Players::Picture::OWN;
	for (int i=0; i<keys.size(); ++i)
	{
		const QString key = keys[i];
		const bool bOwn = key==Players::Picture::OWN;
		Tile* pTile = new Tile(key, bOwn ? QPixmap() : players.getPixmap(Players::Picture{key, QString(), QRectF()}, _name, TILE, devicePixelRatioF()), this);
		pTile->setText(bOwn ? tr("My Picture...") : QString());
		pTile->setAccessibleName(bOwn ? tr("My Picture") : key==Players::Picture::INITIAL ? tr("First letter of the name") : key);
		pTile->setToolTip(bOwn ? tr("An image of this computer: you crop it, and the file is not changed") : QString());
		_pButtons->addButton(pTile, i);
		pGrid->addWidget(pTile, i/COLUMNS, i%COLUMNS);
		connect(pTile, &QAbstractButton::clicked, this, [this, key, bOwn]()
		{
			if (bOwn)
			{
				cropOwn();
			}
			else
			{
				select(key);
			}
		});
	}
	pLayout->addLayout(pGrid);
	QHBoxLayout* pBottom = new QHBoxLayout;
	QLabel* pHelp = new QLabel(tr("\"My Picture\" opens an image of this computer, then you crop it."), this);
	pHelp->setForegroundRole(QPalette::PlaceholderText);
	pBottom->addWidget(pHelp, 1);
	QDialogButtonBox* pButtons = new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel, this);
	pButtons->button(QDialogButtonBox::Ok)->setObjectName("buttonPictureOk");
	pBottom->addWidget(pButtons);
	pLayout->addLayout(pBottom);
	connect(pButtons, &QDialogButtonBox::accepted, this, &QDialog::accept);
	connect(pButtons, &QDialogButtonBox::rejected, this, &QDialog::reject);
	updateOwn();
	select(_picture.key);
	layout()->setSizeConstraint(QLayout::SetFixedSize);
}

void PictureDlg::select(const QString& key)
{
	_picture.key = key;
	for (QAbstractButton* pButton : _pButtons->buttons())
	{
		if (pButton->property("key").toString()==key)
		{
			pButton->setChecked(true);
			pButton->setFocus();
		}
	}
}

/// The picture of the user, if they already have one
void PictureDlg::updateOwn()
{
	Tile* pTile = static_cast<Tile*>(_pButtons->buttons().back());
	pTile->setPixmap(_picture.file.isEmpty() ? QPixmap() : _players.getPixmap(Players::Picture{Players::Picture::OWN, _picture.file, _picture.crop}, _name, TILE, devicePixelRatioF()));
}

void PictureDlg::cropOwn()
{
	PictureCropDlg dialog(_players, _name, _picture, this);
	if (_picture.file.isEmpty())
	{
		const QString path = PictureCropDlg::chooseFile(this);
		const QString& error = path.isEmpty() ? QString() : dialog.open(path);
		if (!error.isEmpty())
		{
			QMessageBox::warning(this, windowTitle(), error);
		}
		if (path.isEmpty() || !error.isEmpty())
		{
			select(_picture.key);
			return;
		}
	}
	if (dialog.exec()==QDialog::Accepted)
	{
		_picture = dialog.getPicture();
		updateOwn();
	}
	select(_picture.key);
}

void PictureDlg::edit(Players& rPlayers, qint64 player, QWidget* pParent, const QString& path)
{
	const Players::Player* pPlayer = rPlayers.find(player);
	if (!pPlayer)
	{
		return;
	}
	const QString title = tr("Picture of %1").arg(pPlayer->name);
	Players::Picture picture = pPlayer->picture;
	QString error;
	bool bAccepted = false;
	if (path.isEmpty())
	{
		PictureDlg dialog(rPlayers, player, pParent);
		bAccepted = dialog.exec()==QDialog::Accepted;
		picture = dialog.getPicture();
	}
	else
	{
		PictureCropDlg dialog(rPlayers, pPlayer->name, picture, pParent);
		error = dialog.open(path);
		bAccepted = error.isEmpty() && dialog.exec()==QDialog::Accepted;
		picture = dialog.getPicture();
	}
	error = bAccepted ? rPlayers.setPicture(player, picture) : error;
	rPlayers.removeUnusedPictures(); // The files which were only tried
	if (!error.isEmpty())
	{
		QMessageBox::warning(pParent, title, error);
	}
}
