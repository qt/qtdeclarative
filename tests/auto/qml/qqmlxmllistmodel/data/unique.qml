import QtQml.XmlListModel

XmlListModel {
    source: "model.xml"
    query: "/Pets/Pet"
    XmlListModelRole { name: "name"; elementName: "name" }
    XmlListModelRole { name: "name"; elementName: "type" }   // duplicate: disabled
    XmlListModelRole { name: "type"; elementName: "type" }   // new role after the duplicate (QTBUG-150852)

}
