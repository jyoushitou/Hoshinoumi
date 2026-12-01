"""Local QML smoke test for the Qt skeleton.

This is not the shipping client; it loads the same QML with a tiny Python
stand-in for AppController so designers can inspect the shell without Qt/C++.
"""
import os
import sys
from pathlib import Path

os.environ.setdefault("QT_QPA_PLATFORM", "offscreen")
os.environ.setdefault("QSG_RHI_BACKEND", "software")
os.environ.setdefault("QT_QPA_FONTDIR", r"C:\Windows\Fonts")

from PySide6.QtCore import QObject, Property, QTimer, Signal, Slot, QUrl
from PySide6.QtGui import QFont, QGuiApplication
from PySide6.QtQml import QQmlApplicationEngine
from PySide6.QtQuick import QQuickWindow
from PySide6.QtQuickControls2 import QQuickStyle

ROOT = Path(__file__).resolve().parents[1]


class AppStub(QObject):
    changed = Signal()
    auth_changed = Signal()

    def __init__(self):
        super().__init__()
        self._backend_base = "http://127.0.0.1:27005"

    @Property(str, constant=True)
    def appVersion(self):
        return "35.11.0.5"

    @Property(str, constant=True)
    def deviceId(self):
        return "preview-device-0001"

    @Property(str, constant=True)
    def deviceName(self):
        return "design-preview"

    @Property(str, constant=True)
    def platform(self):
        return sys.platform

    @Property(str, constant=True)
    def qtVersion(self):
        return "6.12-preview"

    @Property(str, notify=auth_changed)
    def backendBase(self):
        return self._backend_base

    @backendBase.setter
    def backendBase(self, value):
        self._backend_base = value
        self.auth_changed.emit()

    @Property(str, notify=changed)
    def backendState(self):
        return "已连接"

    @Property(bool, notify=changed)
    def backendOnline(self):
        return True

    @Property(int, notify=changed)
    def latencyMs(self):
        return 24

    @Property(str, constant=True)
    def secretBackend(self):
        return "Windows DPAPI"

    @Property(str, constant=True)
    def capabilitiesJson(self):
        return '{"kind":"qt-desktop","supports":{"frameless":true}}'

    @Property(str, notify=auth_changed)
    def userQq(self):
        return "82289153"

    @Property(str, constant=True)
    def settingsPath(self):
        return "preview.ini"

    @Property(bool, notify=auth_changed)
    def loggedIn(self):
        return os.environ.get("QT_PREVIEW_LOGIN") != "1"

    @Property(bool, notify=auth_changed)
    def needsSetup(self):
        return False

    @Property(bool, notify=auth_changed)
    def authBusy(self):
        return False

    @Property(str, notify=auth_changed)
    def authError(self):
        return ""

    @Property("QVariantList", notify=auth_changed)
    def conversations(self):
        return [
            {"target_id": "persona:nao", "name": "友利奈绪", "type": "private", "last_message": "先把 v35.9.35 的会话菜单接上", "updated_at": "2026-11-30 18:20", "unread": 2, "member_count": 0},
            {"target_id": "h_demo", "name": "摄影部", "type": "group", "last_message": "周末去海边拍吗", "updated_at": "2026-11-29 19:58", "unread": 0, "member_count": 8},
        ]

    @Property(int, notify=auth_changed)
    def unreadTotal(self):
        return 2

    @Property(str, notify=auth_changed)
    def activeTarget(self):
        return "persona:nao"

    @Property(str, notify=auth_changed)
    def activeConversationName(self):
        return "友利奈绪"

    @Property(str, notify=auth_changed)
    def activeConversationType(self):
        return "private"

    @Property(int, notify=auth_changed)
    def activeMemberCount(self):
        return 0

    @Property(bool, notify=auth_changed)
    def conversationsLoading(self):
        return False

    @Property(str, notify=auth_changed)
    def conversationsError(self):
        return ""

    @Property("QVariantList", notify=auth_changed)
    def messages(self):
        return [
            {"id": 1, "role": "assistant", "content": "你回来啦。今天外面有点冷，先喝点热的吧。", "created_at": "2026-11-30 18:20", "kind": "", "recalled": False, "recall_notice": "", "image_url": "", "audio_url": "", "failed": False, "pending": False},
            {"id": 2, "role": "user", "content": "刚到家。今天那个方案终于过了。", "created_at": "2026-11-30 18:20", "kind": "", "recalled": False, "recall_notice": "", "image_url": "", "audio_url": "", "failed": False, "pending": False},
            {"id": 3, "role": "assistant", "content": "那很好啊。你上次说怕过不了，我还记着呢。", "created_at": "2026-11-30 18:21", "kind": "", "recalled": False, "recall_notice": "", "image_url": "", "audio_url": "", "failed": False, "pending": False},
        ]

    @Property(bool, notify=auth_changed)
    def messagesLoading(self):
        return False

    @Property(str, notify=auth_changed)
    def historyError(self):
        return ""

    @Property(bool, notify=auth_changed)
    def hasMoreHistory(self):
        return False

    @Slot()
    def loadOlderHistory(self):
        pass

    @Property(bool, notify=auth_changed)
    def sending(self):
        return False

    @Property(str, notify=auth_changed)
    def sendError(self):
        return ""

    @Property(str, notify=auth_changed)
    def recallError(self):
        return ""

    @Property(str, notify=auth_changed)
    def mediaError(self):
        return ""

    @Property(str, notify=auth_changed)
    def mediaNotice(self):
        return ""

    @Property("QVariantList", notify=auth_changed)
    def searchResults(self):
        return []

    @Slot(str)
    def searchMessages(self, query):
        pass

    @Slot()
    def clearSearch(self):
        pass

    @Property("QVariantList", notify=auth_changed)
    def groupMembers(self):
        return []

    @Property(bool, notify=auth_changed)
    def groupMembersLoading(self):
        return False

    @Slot()
    def loadGroupMembers(self):
        pass

    @Property("QVariantList", notify=auth_changed)
    def stickers(self):
        return []

    @Slot()
    def loadStickers(self):
        pass

    @Slot(str)
    def sendSticker(self, data_url):
        pass

    @Slot(str)
    def retryFailed(self, message_id):
        pass

    @Slot(str, str)
    def downloadMedia(self, data_url, kind):
        pass

    @Slot(str, str)
    def openMedia(self, data_url, kind):
        pass

    @Slot(str, str)
    def shareMedia(self, data_url, kind):
        pass

    @Slot("QUrl")
    def sendImageFile(self, file_url):
        pass

    @Slot("QUrl")
    def sendAudioFile(self, file_url):
        pass

    @Property(bool, notify=auth_changed)
    def recording(self):
        return False

    @Property(str, notify=auth_changed)
    def recordError(self):
        return ""

    @Slot()
    def toggleRecording(self):
        pass

    @Slot(str)
    def sendText(self, text):
        pass

    @Slot(str)
    def recallMessage(self, message_id):
        pass

    @Slot(str)
    def selectConversation(self, target):
        pass

    @Slot()
    def refreshConversations(self):
        pass

    @Property(str, notify=auth_changed)
    def realtimeState(self):
        return "已连接"

    @Property(str, notify=auth_changed)
    def lastPush(self):
        return ""

    @Slot()
    def startRealtime(self):
        pass

    @Slot()
    def stopRealtime(self):
        pass

    @Slot()
    def clearPush(self):
        pass

    @Slot()
    def refreshBackend(self):
        pass

    @Slot(str, str, str)
    def login(self, user, password, setup_code=""):
        pass

    @Slot()
    def logout(self):
        pass

    @Slot()
    def reportCapabilities(self):
        pass

    @Slot()
    def minimizeWindow(self):
        pass

    @Slot()
    def toggleMaximize(self):
        pass

    @Slot()
    def closeWindow(self):
        QGuiApplication.quit()

    @Slot()
    def startSystemMove(self):
        pass

    @Slot(str)
    def startSystemResize(self, edge):
        pass


def main():
    app = QGuiApplication(sys.argv)
    app.setFont(QFont("Microsoft YaHei UI", 9))
    QQuickStyle.setStyle("Basic")
    stub = AppStub()
    globals()["_STUB"] = stub
    stub.setParent(app)
    engine = QQmlApplicationEngine()
    engine.rootContext().setContextProperty("clientApp", stub)
    engine.load(QUrl.fromLocalFile(str(ROOT / "qml" / "Main.qml")))
    if not engine.rootObjects():
        return 2
    window = engine.rootObjects()[0]
    if isinstance(window, QQuickWindow):
        QTimer.singleShot(700, lambda: capture(window))
    return app.exec()


def capture(window):
    image = window.grabWindow()
    out = ROOT / "tmp" / "qt-skeleton.png"
    out.parent.mkdir(parents=True, exist_ok=True)
    image.save(str(out))
    print(f"saved {out}")
    QGuiApplication.quit()


if __name__ == "__main__":
    raise SystemExit(main())
