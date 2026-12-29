/* *****************************************************************************
Copyright (c) 2016-2021, The Regents of the University of California (Regents).
All rights reserved.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions are met:

1. Redistributions of source code must retain the above copyright notice, this
   list of conditions and the following disclaimer.
2. Redistributions in binary form must reproduce the above copyright notice,
   this list of conditions and the following disclaimer in the documentation
   and/or other materials provided with the distribution.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND
ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS BE LIABLE FOR
ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
(INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND
ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
(INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

The views and conclusions contained in the software and documentation are those
of the authors and should not be interpreted as representing official policies,
either expressed or implied, of the FreeBSD Project.

REGENTS SPECIFICALLY DISCLAIMS ANY WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE.
THE SOFTWARE AND ACCOMPANYING DOCUMENTATION, IF ANY, PROVIDED HEREUNDER IS
PROVIDED "AS IS". REGENTS HAS NO OBLIGATION TO PROVIDE MAINTENANCE, SUPPORT,
UPDATES, ENHANCEMENTS, OR MODIFICATIONS.

*************************************************************************** */

// Written by: Dr. Stevan Gavrilovic, UC Berkeley

#include "MixedDelegate.h"

#include <QComboBox>
#include <QModelIndex>
#include <QLineEdit>
#include <QPainter>
#include <QApplication>
#include <QGuiApplication>
#include <QTimer>
#include <QStyle>
#include <QStyleOption>


namespace {

// Width reserved at the right edge of a cell for the drop-down indicator
int dropDownIndicatorWidth(const QStyleOptionViewItem &option)
{
    QStyle* style = option.widget ? option.widget->style() : QApplication::style();

    auto width = style->pixelMetric(QStyle::PM_MenuButtonIndicator, &option, option.widget);

    width = qBound(12, width, 20);

    return qMin(width, option.rect.width());
}


// Paints the drop-down arrow at the right edge of the cell, so that the user can see that the
// cell holds a combo box without having to click on it first to bring up the editor
void drawDropDownIndicator(QPainter *painter, const QStyleOptionViewItem &option, const int arrowWidth)
{
    if(arrowWidth <= 0)
        return;

    QStyle* style = option.widget ? option.widget->style() : QApplication::style();

    QStyleOption arrowOption;
    arrowOption.rect = QRect(option.rect.right() - arrowWidth + 1, option.rect.top(), arrowWidth, option.rect.height());
    arrowOption.palette = option.palette;
    arrowOption.state = QStyle::State_Enabled;

    if(option.state & QStyle::State_Selected)
    {
        auto textColor = option.palette.color(QPalette::HighlightedText);
        arrowOption.palette.setColor(QPalette::ButtonText, textColor);
        arrowOption.palette.setColor(QPalette::Text, textColor);
        arrowOption.palette.setColor(QPalette::WindowText, textColor);
    }

    style->drawPrimitive(QStyle::PE_IndicatorArrowDown, &arrowOption, painter, option.widget);
}


// Paints the cell contents, leaving room for - and then drawing - the drop-down arrow
void paintAsDropDown(QPainter *painter, const QStyleOptionViewItem &option, QStyleOptionViewItem &textOption)
{
    const auto arrowWidth = dropDownIndicatorWidth(option);

    // Draw the selection highlight over the full cell, the item itself is painted into a narrower rect
    if(option.state & QStyle::State_Selected)
        painter->fillRect(option.rect, option.palette.highlight());

    textOption = option;
    textOption.rect = option.rect.adjusted(0, 0, -arrowWidth, 0);

    drawDropDownIndicator(painter, option, arrowWidth);
}

}

MixedDelegate::MixedDelegate(QObject *parent) : QItemDelegate(parent)
{
    items = QStringList({"NONE"});
}


QWidget *MixedDelegate::createEditor(QWidget *parent, const QStyleOptionViewItem &/* option */, const QModelIndex &index) const
{

    if(!this->isPreferred(index))
    {
        QComboBox *editor = new QComboBox(parent);
        editor->setFrame(false);
        editor->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);
        editor->setVisible(true);
        editor->addItems(items);
        editor->setEditable(isEditable);

    // When the editor is created by a mouse click, drop the list open right away so that the user
    // gets the choices from a single click instead of having to click the cell and then the arrow.
    // Editable combo boxes are left alone - an open list would swallow the keystrokes of a user who
    // means to type a value in. The mouse-button test keeps keyboard navigation of the table free of
    // popups, since arrow keys also trigger editing on these tables.
    if(!isEditable && QGuiApplication::mouseButtons().testFlag(Qt::LeftButton))
        QTimer::singleShot(0, editor, [editor](){ editor->showPopup(); });

        return editor;
    }
    else
    {
        QWidget *editor = new QWidget(parent);
        editor->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);
        editor->setVisible(true);
        editor->setDisabled(true);

        return editor;
    }

    return nullptr;
}


void MixedDelegate::setEditorData(QWidget *editor, const QModelIndex &index) const
{
    auto value = index.model()->data(index, Qt::DisplayRole).toString();

    if(value.isEmpty())
        return;


    QComboBox *comboBox = dynamic_cast<QComboBox*>(editor);
    if(comboBox)
        comboBox->setCurrentText(value);
}

bool MixedDelegate::isPreferred(const QModelIndex &index) const
{
    auto row = index.row();
    auto model = index.model();
    auto sIndex = model->index(row,col);
    auto str = model->data(sIndex).toString();

    if(str.compare("Preferred") == 0)
        return true;

    return false;
}

void MixedDelegate::paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    // A "Preferred" cell has no editor, so it gets no drop-down arrow either
    if(this->isPreferred(index))
    {
        painter->fillRect(option.rect, option.palette.mid());
        return;
    }

    QStyleOptionViewItem textOption;
    paintAsDropDown(painter, option, textOption);

    QItemDelegate::paint(painter, textOption, index);
}


void MixedDelegate::setModelData(QWidget *editor, QAbstractItemModel *model, const QModelIndex &index) const
{

    QComboBox *comboBox = dynamic_cast<QComboBox*>(editor);

    if(comboBox)
    {
        auto value = comboBox->currentText();

        model->setData(index, value, Qt::EditRole);
    }

}


void MixedDelegate::updateEditorGeometry(QWidget *editor, const QStyleOptionViewItem &option, const QModelIndex &/* index */) const
{
    editor->setGeometry(option.rect);
}


void MixedDelegate::setItems(const QStringList &newItems)
{
    items = newItems;
}


void MixedDelegate::updateComboBoxValues(const QStringList& vals)
{
    items = vals;
}


void MixedDelegate::setIsEditable(bool newIsEditable)
{
    isEditable = newIsEditable;
}


void MixedDelegate::setIsComboBoxEditable(bool newIsEditable)
{
    isEditable = newIsEditable;
}


