/* *****************************************************************************
Copyright (c) 2016-2017, The Regents of the University of California (Regents).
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

// Written by: Stevan Gavrilovic

#include "CustomVisualizationWidget.h"
#include "QGISVisualizationWidget.h"
#include "OpenSRAResultsPostProcessor.h"
#include "sectiontitle.h"
#include "ShakeMapWidget.h"

// GIS headers
#include <qgsvectorlayer.h>
#include <qgsmaplayer.h>
#include <qgslayertree.h>
#include <qgslayertreemodel.h>
#include <qgslayertreeview.h>
#include <qgslayertreegroup.h>
#include <qgisapp.h>

#include <QListWidget>
#include <QVBoxLayout>
#include <QGroupBox>
#include <QLineEdit>
#include <QPushButton>
#include <QJsonObject>
#include <QCheckBox>
#include <QMessageBox>
#include <QDebug>
#include <QJsonDocument>
#include <QNetworkReply>
#include <QJsonArray>
#include <QTreeView>
#include <QPushButton>
#include <QSplitter>
#include <QToolButton>
#include <QResizeEvent>


CustomVisualizationWidget::CustomVisualizationWidget(QGISVisualizationWidget* visWidget, QWidget *parent)
    : SimCenterAppWidget(parent), theVisualizationWidget(visWidget)
{
    this->setContentsMargins(0,0,0,0);

    landslideLayer = nullptr;
    liquefactionLayer = nullptr;
    geologicMapLayer = nullptr;

    baseCGSURL = "https://gis.conservation.ca.gov/server/rest/services/CGS/Geologic_Map_of_California/MapServer";

    QVBoxLayout *mainLayout = new QVBoxLayout();
    mainLayout->setContentsMargins(5,0,0,0);
    mainLayout->setSpacing(0);

    QHBoxLayout *theHeaderLayout = new QHBoxLayout();
    theHeaderLayout->setContentsMargins(0,0,0,0);
    SectionTitle *label = new SectionTitle();
    label->setText(QString("Visualization"));
//    label->setMinimumWidth(150);

    theHeaderLayout->addWidget(label);
    QSpacerItem *spacer = new QSpacerItem(50,0);
    theHeaderLayout->addItem(spacer);
    theHeaderLayout->addStretch(1);

    theVizLayout = new QSplitter(this);
    visWidget->setContentsMargins(0,0,0,0);

    theVizLayout->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    theVizLayout->setMinimumSize(1, 1);

    // QgisApp contains many toolbars whose combined size hint is wider than a
    // typical laptop screen. It is embedded here as a widget, so explicitly
    // allow both wrapper levels to shrink and let QGIS reflow its map canvas
    // and toolbars into the width assigned by the splitter.
    theVisualizationWidget->setMinimumSize(1, 1);
    if (auto* qgisApp = theVisualizationWidget->getQgis())
        qgisApp->setMinimumSize(1, 1);

    auto visSelectBox = this->getVisSelectionGroupBox();

    QWidget* theLeftHandWidget = new QWidget(this);
    theLeftHandWidget->setSizePolicy(QSizePolicy::Preferred,QSizePolicy::Expanding);

    QVBoxLayout *theLeftHandLayout = new QVBoxLayout(theLeftHandWidget);
    theLeftHandLayout->setContentsMargins(0, 0, 0, 0);

    theLeftHandLayout->addWidget(visSelectBox);

    theVizLayout->addWidget(theLeftHandWidget);

    theVizLayout->addWidget(theVisualizationWidget);
    theVizLayout->setStretchFactor(1,1);

    mainLayout->addLayout(theHeaderLayout);
    mainLayout->addWidget(theVizLayout);

    this->setLayout(mainLayout);

    // Now add the left splitter handle
    // Note: index 0 handle is always hidden, index 1 is between the two widgets
    QSplitterHandle *handleLeft = theVizLayout->handle(1);

    if(handleLeft == nullptr)
    {
        qDebug()<<"Error getting the handle";
        return;
    }

    handleLeft->setEnabled(false);

    auto buttonHandle = new QToolButton(handleLeft);
    QVBoxLayout *layout = new QVBoxLayout(handleLeft);
    layout->setSpacing(0);
    layout->setContentsMargins(0, 0, 0, 0);

    theVizLayout->setHandleWidth(15);

    buttonHandle->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);
    buttonHandle->setDown(false);
    buttonHandle->setAutoRaise(false);
    buttonHandle->setCheckable(false);
    buttonHandle->setArrowType(Qt::RightArrow);
    buttonHandle->setStyleSheet("QToolButton{border:0px solid}; QToolButton:pressed {border:0px solid}");
    buttonHandle->setIconSize(buttonHandle->size());
    // The arrow is decorative; without this it swallows mouse events and the
    // splitter handle underneath can never be dragged.
    buttonHandle->setAttribute(Qt::WA_TransparentForMouseEvents);
    layout->addWidget(buttonHandle);

    theOpenSRAPostProcessor = new OpenSRAResultsPostProcessor(this,theVisualizationWidget);
    theOpenSRAPostProcessor->setMinimumWidth(180);
    theOpenSRAPostProcessor->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
    theVizLayout->addWidget(theOpenSRAPostProcessor);
    theVizLayout->setStretchFactor(0, 0);
    theVizLayout->setStretchFactor(1, 1);
    theVizLayout->setStretchFactor(2, 0);

    // A manual drag of any splitter handle is a deliberate choice of pane
    // sizes; remember it so the automatic rebalance stops overriding it.
    // (Programmatic setSizes() calls do not emit splitterMoved.)
    connect(theVizLayout, &QSplitter::splitterMoved, this,
            [this]() { userAdjustedVizSizes = true; });

    // Now add the right splitter handle
    // Note: index 0 handle is always hidden, index 1 is between the two widgets

    auto idxR = theVizLayout->indexOf(theOpenSRAPostProcessor);
    handleRight = theVizLayout->handle(idxR);

    if(handleRight == nullptr)
    {
        qDebug()<<"Error getting the handle";
        return;
    }

    auto buttonHandleRight = new QToolButton(handleRight);
    QVBoxLayout *layoutRight = new QVBoxLayout(handleRight);
    layoutRight->setSpacing(0);
    layoutRight->setContentsMargins(0, 0, 0, 0);

    buttonHandleRight->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);
    buttonHandleRight->setDown(false);
    buttonHandleRight->setAutoRaise(false);
    buttonHandleRight->setCheckable(false);
    buttonHandleRight->setArrowType(Qt::LeftArrow);
    buttonHandleRight->setStyleSheet("QToolButton{border:0px solid}; QToolButton:pressed {border:0px solid}");
    buttonHandleRight->setIconSize(buttonHandleRight->size());
    // Decorative arrow; let drags pass through to the splitter handle.
    buttonHandleRight->setAttribute(Qt::WA_TransparentForMouseEvents);
    layoutRight->addWidget(buttonHandleRight);

    this->resultsShow(false);
}


CustomVisualizationWidget::~CustomVisualizationWidget()
{

}


bool CustomVisualizationWidget::outputToJSON(QJsonObject &jsonObject)
{
    return true;
}


bool CustomVisualizationWidget::inputFromJSON(QJsonObject &jsonObject)
{
    return true;
}


int CustomVisualizationWidget::processResults(QString &filenameResults)
{
    // importResults throws QString on a missing/unreadable results file; an exception
    // escaping this slot would terminate the app under Qt6 (no error dialog)
    try {
        const int result = theOpenSRAPostProcessor->importResults(filenameResults);
        if (result != 0)
            return result;
    } catch (const QString& msg) {
        errorMessage(msg);
        return -1;
    } catch (const std::exception& e) {
        errorMessage(QString("Error importing results: ") + e.what());
        return -1;
    }

    this->resultsShow(true);

    return 0;
}


QGroupBox* CustomVisualizationWidget::getVisSelectionGroupBox(void)
{
    QGroupBox* groupBox = new QGroupBox("Select Data to Visualize");
    // No maximum width: if this pane is shown, the splitter decides its size.
    groupBox->setSizePolicy(QSizePolicy::Preferred,QSizePolicy::Minimum);
    //    groupBox->setStyleSheet("background-color: white;");

    auto layout = new QVBoxLayout();
    groupBox->setLayout(layout);

    auto mapDataLabel = new QLabel("Prepackaged maps and\ndata sets:");
    mapDataLabel->setStyleSheet("font-weight: bold; color: black");

    CGS1Checkbox = new QCheckBox("CGS Geologic Map (Ref.)");
    CGS2Checkbox = new QCheckBox("CGS Liquefaction Susceptibility\nMap (Ref.)");
    CGS3Checkbox = new QCheckBox("CGS Landslide Susceptibility\nMap (Ref.)");

    connect(CGS1Checkbox,&QCheckBox::clicked,this,&CustomVisualizationWidget::showCGSGeologicMap);
    connect(CGS2Checkbox,&QCheckBox::clicked,this,&CustomVisualizationWidget::showCGSLiquefactionMap);
    connect(CGS3Checkbox,&QCheckBox::clicked,this,&CustomVisualizationWidget::showCGSLandslideMap);

    layout->addWidget(mapDataLabel);
    layout->addWidget(CGS1Checkbox);
    layout->addWidget(CGS2Checkbox);
    layout->addWidget(CGS3Checkbox);

    layout->addStretch();

    return groupBox;
}


void CustomVisualizationWidget::showCGSLandslideMap(bool state)
{
    if(state == false)
    {
        if(landslideLayer != nullptr)
        {
//            theVisualizationWidget->removeLayerFromMapAndTree(landslideLayer->layerId());
            delete landslideLayer;
            landslideLayer = nullptr;
        }

        return;
    }


    if(landslideLayer == nullptr)
    {
        //QString mapServerUrl =  "https://gis.conservation.ca.gov/server/rest/services/CGS/MS58_LandslideSusceptibility_Classes/MapServer";
//        landslideLayer = theVisualizationWidget->createAndAddMapServerLayer(mapServerUrl,"Landslide Susceptibility Map",nullptr);
    }

}


void CustomVisualizationWidget::showCGSGeologicMap(bool state)
{
    if(state == false)
    {
        if(geologicMapLayer != nullptr)
        {
            theVisualizationWidget->removeLayer(geologicMapLayer);
            geologicMapLayer = nullptr;
        }

        return;
    }

//    if(geologicMapLayer == nullptr)
//        geologicMapLayer = theVisualizationWidget->createAndAddMapServerLayer(baseCGSURL,"California Geological Map",nullptr);

}


void CustomVisualizationWidget::showCGSLiquefactionMap(bool state)
{
    if(state == false)
    {
        if(liquefactionLayer != nullptr)
        {
            theVisualizationWidget->removeLayer(liquefactionLayer);
            liquefactionLayer = nullptr;
        }

        return;
    }

    if(liquefactionLayer == nullptr)
    {
        // QString mapServerUrl =  "https://gis.conservation.ca.gov/server/rest/services/CGS_Earthquake_Hazard_Zones/SHP_Liquefaction_Zones/MapServer";
//        liquefactionLayer = theVisualizationWidget->createAndAddMapServerLayer(mapServerUrl,"Liquefaction Zones Map",nullptr);
    }

}



void CustomVisualizationWidget::resultsShow(bool value)
{
    resultsAreVisible = value;

    if(value)
    {
        updateVisualizationSizes(true);
    }
    else
    {
        // Set the splitter handle sizes
        theVizLayout->setSizes({0, 1, 0});
    }

    handleRight->setEnabled(value);
}


void CustomVisualizationWidget::resizeEvent(QResizeEvent* event)
{
    SimCenterAppWidget::resizeEvent(event);

    if (resultsAreVisible)
        updateVisualizationSizes();
}


void CustomVisualizationWidget::updateVisualizationSizes(bool ensureResultsVisible)
{
    if (theVizLayout == nullptr)
        return;

    // Once the user has dragged a splitter handle, their chosen pane sizes
    // win: skip the automatic rebalance. The one exception is a fresh results
    // import whose pane is still collapsed — it must be given a width.
    if (userAdjustedVizSizes)
    {
        if (!ensureResultsVisible)
            return;
        const auto sizes = theVizLayout->sizes();
        if (sizes.size() == 3 && sizes.at(2) > 0)
            return;
    }

    // Rebalance on every window resize. Results normally use one quarter of
    // the available width, but stay between 180 and 400 px; the map receives
    // all remaining space and therefore continues resizing with the window.
    const int availableWidth = qMax(1, theVizLayout->width() - 2 * theVizLayout->handleWidth());
    int resultsWidth = qBound(180, availableWidth / 4, 400);
    if (availableWidth > 420)
        resultsWidth = qMin(resultsWidth, availableWidth - 240);
    const int mapWidth = qMax(1, availableWidth - resultsWidth);

    theVizLayout->setSizes({0, mapWidth, resultsWidth});
}


void CustomVisualizationWidget::clearResults()
{
    theOpenSRAPostProcessor->clear();
    CGS1Checkbox->setChecked(false);
    CGS2Checkbox->setChecked(false);
    CGS3Checkbox->setChecked(false);

    this->resultsShow(false);
}



void CustomVisualizationWidget::clear()
{
    theVisualizationWidget->clear();
    this->clearResults();
}
