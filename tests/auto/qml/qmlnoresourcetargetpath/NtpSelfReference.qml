pragma Strict
import QtQml

QtObject {
    // The inline component makes the document refer to itself.
    component Inner: QtObject {}

    final property NtpLateHolder holder: NtpLateHolder {}
    final property Inner inner: Inner {}
    property real lateLife: holder.late.life

    function poke(): void { holder.late.life = 1 }
}
