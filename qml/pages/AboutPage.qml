import QtQuick 2.0
import Sailfish.Silica 1.0

Page {
    allowedOrientations: Orientation.All

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height + Theme.paddingLarge

        VerticalScrollDecorator {}

        Column {
            id: column
            width: parent.width
            spacing: Theme.paddingLarge

            PageHeader { title: qsTr("About") }

            Image {
                anchors.horizontalCenter: parent.horizontalCenter
                width: Theme.itemSizeLarge * 1.5
                height: width
                source: "file:///usr/share/icons/hicolor/172x172/apps/harbour-felisbattery.png"
                fillMode: Image.PreserveAspectFit
            }

            Column {
                width: parent.width
                spacing: Theme.paddingSmall

                Label {
                    width: parent.width
                    text: "FelisBattery"
                    horizontalAlignment: Text.AlignHCenter
                    font.pixelSize: Theme.fontSizeLarge
                }

                Label {
                    width: parent.width
                    text: qsTr("Version %1").arg(batteryMonitor.appVersion)
                    horizontalAlignment: Text.AlignHCenter
                    color: Theme.highlightColor
                }
            }

            Label {
                width: parent.width - 2 * Theme.horizontalPageMargin
                x: Theme.horizontalPageMargin
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                text: qsTr("A simple battery monitor and charging diagnostic utility for Jolla Phone 2026.")
            }

            Label {
                width: parent.width - 2 * Theme.horizontalPageMargin
                x: Theme.horizontalPageMargin
                wrapMode: Text.WordWrap
                color: Theme.secondaryColor
                font.pixelSize: Theme.fontSizeSmall
                text: qsTr("Detailed charging diagnostics are designed and tested for Jolla Phone 2026. Other devices are unsupported, but you can try them; basic information from /sys/class/power_supply/battery may work.")
            }

            Label {
                width: parent.width - 2 * Theme.horizontalPageMargin
                x: Theme.horizontalPageMargin
                wrapMode: Text.WordWrap
                color: Theme.secondaryColor
                font.pixelSize: Theme.fontSizeSmall
                text: qsTr("FelisBattery is read-only. It does not change charging controls or write to sysfs.")
            }

            Separator { width: parent.width; color: Theme.secondaryColor }

            Label {
                width: parent.width - 2 * Theme.horizontalPageMargin
                x: Theme.horizontalPageMargin
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                font.pixelSize: Theme.fontSizeMedium
                text: qsTr("Created by Michal with the assistance of Klára (AI).")
            }

            BackgroundItem {
                width: parent.width
                height: Theme.itemSizeSmall
                Label {
                    anchors.centerIn: parent
                    text: qsTr("License: %1").arg("GPL-3.0-or-later")
                    color: Theme.secondaryColor
                    font.pixelSize: Theme.fontSizeSmall
                }
                onClicked: Qt.openUrlExternally("https://www.gnu.org/licenses/gpl-3.0.html")
            }

            Separator { width: parent.width; color: Theme.secondaryColor }

            BackgroundItem {
                width: parent.width
                height: Theme.itemSizeMedium
                Column {
                    x: Theme.horizontalPageMargin
                    width: parent.width - 2*x
                    anchors.verticalCenter: parent.verticalCenter
                    Label { width: parent.width; text: qsTr("Source code"); color: Theme.highlightColor }
                    Label { width: parent.width; text: "GitHub · MiPal666"; color: Theme.secondaryColor; font.pixelSize: Theme.fontSizeSmall }
                }
                onClicked: Qt.openUrlExternally("https://github.com/MiPal666/FelisBattery")
            }

            BackgroundItem {
                width: parent.width
                height: Theme.itemSizeMedium
                Column {
                    x: Theme.horizontalPageMargin
                    width: parent.width - 2*x
                    anchors.verticalCenter: parent.verticalCenter
                    Label { width: parent.width; text: qsTr("Felis applications website"); color: Theme.highlightColor }
                    Label { width: parent.width; text: "apps.feliscatus.cz"; color: Theme.secondaryColor; font.pixelSize: Theme.fontSizeSmall }
                }
                onClicked: Qt.openUrlExternally("https://apps.feliscatus.cz")
            }

            Separator { width: parent.width; color: Theme.secondaryColor }

            Label {
                width: parent.width - 2 * Theme.horizontalPageMargin
                x: Theme.horizontalPageMargin
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                font.pixelSize: Theme.fontSizeSmall
                font.italic: true
                color: Theme.secondaryColor
                text: qsTr("Part of the Felis application family")
            }
        }
    }
}
