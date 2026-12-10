# Copyright (C) 2022 The Qt Company Ltd.
# SPDX-License-Identifier: BSD-3-Clause

add_subdirectory(Confused)
add_subdirectory(CppAuto)
add_subdirectory(WithSubDir)
add_subdirectory(CppShadowsQml)

set(cpp_sources
    ambiguous.h
    birthdayparty.cpp birthdayparty.h
    collector.h
    convertQJSPrimitiveValueToNumeric.h
    cppbaseclass.h
    cppobj.h
    derivedgadget.h
    detachedreferences.h
    druggeljug.h
    dummyobjekt.h
    dynamicmeta.h
    enumproblems.h
    enumProperty.h
    enumShadowing.h
    finalMethods.h
    getOptionalLookup.h
    gadgetwithenum.h
    invisible.h
    largeValueType.h
    listprovider.h
    nameholder.h
    overriddenattachedslot.h
    listsingleton.h
    multiforeign.h
    objectwithmethod.h
    opaque.h
    person.cpp person.h
    propertymap.h
    qmlusing.h
    recursiveObject.h
    refuseWrite.h
    resettable.h
    scriptstringholder.h
    sequenceToIterable.h
    sequencetypeexample.cpp sequencetypeexample.h
    shadowingSingleton.h
    state.h
    takeenums.h
    takenumber.cpp takenumber.h
    theme.cpp theme.h
    timelinetheme.cpp timelinetheme.h
    variantMapLookup.h
    variantreturn.h
    weathermoduleurl.h
    wrapwithvariant.h
    withlength.h
)

set(qml_files
    AccessModelMethodsFromOutside.qml
    Action.qml
    AliasOrder.qml
    AnonymousComposite.qml
    AnotherScriptString.qml
    ArraySequenceLengthInterop.qml
    B.qml
    BadType.qml
    BaseConstraint.qml
    BaseMember.qml
    BindingExpression.qml
    BindingToScriptStringProperty.qml
    Categorizer.qml
    CategorizerBase.qml
    CxxTypeFromDir.qml
    CxxTypeFromImplicit.qml
    Cycle1.qml
    Cycle2.qml
    Cycle3.qml
    CppMethodListReturnType.qml
    DeduplicateConversionOrigins.qml
    derivedGadget.qml
    Dummy.qml
    Dummy2.qml
    EditConstraint.qml
    Enums.qml
    EnumShadowingUser.qml
    EnumShadowingMixedDerived.qml
    EnumShadowingQmlBase.qml
    EnumShadowingQmlDerived.qml
    FinalProperty.qml
    Foozle.qml
    GetOptionalLookupNonVoidableBase.qml
    GetOptionalLookupOnQJSValueNonStrict.qml
    GetOptionalLookupShadowed.qml
    Loopy.qml
    MyObject.qml
    NotificationItem.qml
    NotificationsUtils.js
    OkType.qml
    Panel.qml
    Planner.qml
    ProgressBar/Keyframe.qml
    ProgressBar/KeyframeGroup.qml
    ProgressBar/ProgressBar.ui.qml
    ProgressBar/Root.qml
    ProgressBar/Timeline.qml
    ProgressBar/TimelineAnimation.qml
    RootWithoutId.qml
    Satisfaction.qml
    SelectionRectangle.qml
    ShadowedObjectName.qml
    ShadowedObjectNameDerived.qml
    SignalOrder.qml
    StoreMetaEnum.qml
    Test.qml
    TestCase.qml
    ValueTypeArgument.qml
    Variable.qml
    WindowDerived.qml
    aliasLookup.qml
    aliasToAliasResolutionSkipCorruption.qml
    aliasToLocalAlias.qml
    ambiguous1/Ambiguous.qml
    ambiguous2/Ambiguous.qml
    ambiguousAs.qml
    ambiguousSignals.qml
    anchorsFill.qml
    anonymousCompositeUser.qml
    argumentConversion.qml
    array.qml
    arrayCtor.qml
    asCast.qml
    attachedBaseEnum.qml
    autoImportDirect.qml
    autoImportDirect2.qml
    autoImportDirect20.qml
    autoImportDirect25.qml
    autoImportIndirect.qml
    autoImportIndirect2.qml
    autoImportIndirect20.qml
    autoImportIndirect25.qml
    badSequence.qml
    basicBlocksWithBackJump.qml
    basicBlocksWithBackJump_infinite.qml
    basicDTZ.qml
    bindToValueType.qml
    blockComments.qml
    boolCoercions.qml
    boolPointerMerge.qml
    brokenAs.qml
    boundComponents.qml
    callContextPropertyLookupResult.qml
    callFactory.qml
    callObjectLookupOnNull.qml
    callWithSpread.qml
    missingArgument.qml
    childobject.qml
    aotLocalsGarbage.qml
    collector.qml
    ensureWrapperOnDeletedObject.qml
    colorAsVariant.qml
    colorString.qml
    compareOriginals.qml
    comparisonTypes.qml
    componentReturnType.qml
    compositeTypeMethod.qml
    compositesingleton.qml
    conditionalEval.qml
    consoleObject.qml
    consoleTrace.qml
    construct.qml
    contextParam.qml
    conversionDecrement.qml
    conversionInDeadCode.qml
    conversions.qml
    conversions2.qml
    convertPrimitiveToVar.qml
    convertQJSPrimitiveValueToNumeric.qml
    convertToOriginalReadAcumulatorForUnaryOperators.qml
    ctorArgumentConversion.qml
    curlygrouped.qml
    cycleHead.qml
    dateConstruction.qml
    dateConversions.qml
    deadContext.qml
    deadContext2.qml
    deadContext3.qml
    deadShoeSize.qml
    deadStoreLoop.qml
    destroyAndToString.qml
    detachOnAssignment.qml
    detachedListAssignment.qml
    detachedreferences.qml
    dialog.qml
    dialogButtonBox.qml
    disappearingArrowFunction.qml
    dynamicObjectProperty.qml
    dynamicscene.qml
    enforceSignature.qml
    enumConversion.qml
    enumFromBadSingleton.qml
    enumInvalid.qml
    enumLookup.qml
    enumMarkedAsFlag.qml
    enumProblems.qml
    overriddenAttachedSlot.qml
    enumScope.qml
    enumsInOtherObject.qml
    enumsUser.qml
    equalityQObjects.qml
    equalityQUrl.qml
    equalityTestsWithNullOrUndefined.qml
    equalityVarAndNonStorable.qml
    equalityVarWithOutConversion.qml
    equalsUndefined.qml
    exceptionFromInner.qml
    excessiveParameters.qml
    extendedTypes.qml
    extra/extra.qml
    failures.qml
    fallbacklookups.qml
    fallbackresettable.qml
    finalMethods.qml
    finalUser.qml
    flagEnum.qml
    fromBoolValue.qml
    funcWithParams.qml
    functionCallInitCrash.qml
    functionLookup.qml
    functionReturningVoid.qml
    functionTakingVar.qml
    getOptionalLookup.qml
    globals.qml
    idAccess.qml
    idVsMember.qml
    ignoredFunctionReturn.qml
    immediateQuit.qml
    imports/QmlBench/Globals.qml
    imports/ShadowTypes/Infinity.qml
    imports/ShadowTypes/Math.qml
    imports/ShadowTypes/Plugh.qml
    importsFromImportPath.qml
    indirectlyShadowable.qml
    infinities.qml
    infinitiesToInt.qml
    insertContextOnInvalidType.qml
    intEnumCompare.qml
    intOverflow.qml
    intToEnum.qml
    interactive.qml
    interceptor.qml
    internalConversion.qml
    invalidateCompositeType.qml
    invisibleBase.qml
    invisibleListElementType.qml
    invisibleTypes.qml
    isnan.qml
    iterateUnknownValue.qml
    iteration.qml
    javaScriptArgument.qml
    jsArrayMethods.qml
    jsArrayMethodsUntyped.qml
    jsArrayMethodsWithParams.qml
    jsArrayMethodsWithParamsUntyped.qml
    jsMathObject.qml
    jsimport.qml
    jsmoduleimport.qml
    jsonArrayToStringList.qml
    layouts.qml
    letAndConst.qml
    library.js
    listAsArgument.qml
    listConversion.qml
    listIndices.qml
    listOfInlineComponent.qml
    listOfInvisible.qml
    listPropertyAsModel.qml
    listToString.qml
    listlength.qml
    lookupSignatureAliasOrder.qml
    lookupSignatureOnObjectLiteral.qml
    lookupSignatureSignalOrder.qml
    lostContextObject.qml
    markJSValue.qml
    markRecursive.qml
    math.qml
    mathMinMax.qml
    mathOperations.qml
    mathStaticProperties.qml
    mergeSideEffects.qml
    mergedObjectRead.qml
    mergedObjectWrite.qml
    methodOnListLookup.qml
    methods.qml
    modulePrefix.qml
    moveAliasedRegister.qml
    moveRegVoid.qml
    multiAdjust.qml
    multiRedirect.qml
    multiforeign.qml
    multipleCtors.qml
    namespaceWithEnum.qml
    noBindingLoop.qml
    noBuiltinsImport.qml
    noQQmlData.qml
    nonNotifyable.qml
    noscope.qml
    notEqualsInt.qml
    notNotString.qml
    nullAccess.qml
    nullAccessInsideSignalHandler.qml
    nullComparison.qml
    nullishCoalescing.qml
    numbersInJsPrimitive.qml
    objectInVar.qml
    objectLiteralStore.qml
    objectLookupOnListElement.qml
    objectWithStringListMethod.qml
    oldEnum.qml
    opaque.qml
    optionalComparison.qml
    outOfBounds.qml
    overriddenMember.qml
    ownProperty.qml
    page.qml
    parentProp.qml
    popContextAfterRet.qml
    prefixedMetaType.qml
    pressAndHoldButton.qml
    propertyMap.qml
    qmlUsing.qml
    qtbug113150.qml
    qtfont.qml
    reduceWithNullThis.qml
    readEnumFromInstance.qml
    readonlyListProperty.qml
    registerPropagation.qml
    registerelimination.qml
    renameAdjust.qml
    resettable.qml
    returnAfterReject.qml
    revisions.qml
    scopeIdLookup.qml
    scopeVsObject.qml
    scopedEnum.qml
    script.js
    script.mjs
    sequenceToIterable.qml
    sequenceToIterable2.qml
    setLookupConversion.qml
    setLookupOriginalScope.qml
    shadowedAsCasts.qml
    shadowedMethod.qml
    shadowedPrimitiveCmpEqNull.qml
    shadowingSingleton.qml
    cppShadowsQml.qml
    shared/Slider.qml
    shifts.qml
    sideEffectOnArgument.qml
    signal.qml
    signalHandler.qml
    signalIndexMismatch.qml
    signalsWithLists.qml
    signatureIgnored.qml
    specificParent.qml
    splice.qml
    storeElementSideEffects.qml
    stringArg.qml
    stringLength.qml
    stringToByteArray.qml
    structuredValueType.qml
    multiEnginePropertyCache.qml
    takeEnums.qml
    takenumber.qml
    testlogger.js
    text.qml
    themerbad.qml
    themergood.qml
    thisObject.qml
    throwObjectName.qml
    toString.qml
    topLevelComponent.qml
    translation.qml
    trigraphs.qml
    trivialSignalHandler.qml
    typePropagationLoop.qml
    typePropertyClash.qml
    typeReferences.qml
    typeReferencesInterpreted.qml
    typedArray.qml
    unclearComponentBoundaries.qml
    undefinedResets.qml
    undefinedToDouble.qml
    unknownAttached.qml
    unknownParameter.qml
    unknownUnderlyingType.qml
    unqualifiedInlineComponent.qml
    unqualifiedLostEnclosingContextObject.qml
    unqualifiedLostEnclosingContextObjectSwapped.qml
    unqualifiedLostScopeObject.qml
    unqualifiedLostScopeObjectStore.qml
    unqualifiedName/Main.qml
    unqualifiedName/Addressable.qml
    unqualifiedName/AddressableBoundIds.qml
    unqualifiedName/AddressableBoundRoot.qml
    unqualifiedName/AddressableIds.qml
    unqualifiedName/AddressableRoot.qml
    unqualifiedName/BoundIds.qml
    unqualifiedName/BoundIdsRoot.qml
    unqualifiedName/BoundRoot.qml
    unqualifiedName/Ids.qml
    unqualifiedName/IdsRoot.qml
    unqualifiedName/Root.qml
    unqualifiedName/Swapped.qml
    unqualifiedName/SwappedBoundRoot.qml
    unqualifiedName/SwappedIds.qml
    unqualifiedName/SwappedRoot.qml
    unqualifiedName/SwappedType.qml
    unqualifiedName/SwappedTypeBoundRoot.qml
    unqualifiedName/SwappedTypeRoot.qml
    unqualifiedName/Type.qml
    unqualifiedName/TypeBoundRoot.qml
    unqualifiedName/TypeRoot.qml
    unqualifiedPropertyChangesTarget.qml
    unqualifiedPropertyChangesTargetShadowsGlobal.qml
    unqualifiedScriptStringChangingScope.qml
    unqualifiedScriptStringContextHierarchy.qml
    unqualifiedScriptStringGlobalName.qml
    unqualifiedScriptStringId.qml
    unstoredUndefined.qml
    unusedAttached.qml
    urlString.qml
    usingCxxTypesFromFileImports.qml
    valueTypeCast.qml
    valueTypeCopy.qml
    valueTypeDefault.qml
    valueTypeLists.qml
    valueTypeProperty.qml
    valueTypeReference.qml
    variantMap.qml
    variantMapLookup.qml
    variantReturn.qml
    variantlist.qml
    versionmismatch.qml
    voidConversion.qml
    voidfunction.qml
    writeBackReferenceObject.qml
    writeback.qml
)

set(qml_module_dependencies
    QtQuick
    QtQuick.Controls
    QtQuick.Templates
    QtQuick.Shapes
)
set(cmake_target_dependencies Qt::Quick Qt::QuickTemplates2 Qt::QuickShapesPrivate)

if(QT_FEATURE_qml_labs)
    list(APPEND qml_files
        fileDialog.qml
        dummy_imports.qml
    )
    list(APPEND qml_module_dependencies QtQuick.Dialogs)
    list(APPEND cmake_target_dependencies Qt::QuickDialogs2)
endif()

set(resource_files
    ProgressBar/built-with-Qt_Large.png
    imports/AutoImport/Dummy.qml
    imports/AutoImport/qmldir
    imports/AutoImportTarget/Thing20.qml
    imports/AutoImportTarget/Thing25.qml
    imports/AutoImportTarget/qmldir
    imports/CppAutoTarget/Thing20.qml
    imports/CppAutoTarget/Thing27.qml
    imports/CppAutoTarget/qmldir
    imports/QmlBench/qmldir
    imports/ShadowTypes/qmldir
)

# The singletons named like globals must only be visible where ShadowTypes is imported.
set_source_files_properties(
    "imports/ShadowTypes/Infinity.qml"
    "imports/ShadowTypes/Math.qml"
    "imports/ShadowTypes/Plugh.qml"
    PROPERTIES QT_QML_SKIP_QMLDIR_ENTRY TRUE
)

if(NOT OHOS)
    # Cannot have multiple modules of same URI in version-decorated subdirs on HarmonyOS
    list(APPEND resource_files
        imports/AutoImportTarget.2/Thing20.qml
        imports/AutoImportTarget.2/Thing25.qml
        imports/AutoImportTarget.2/Thing26.qml
        imports/AutoImportTarget.2/qmldir
        imports/AutoImportTarget.2.5/Thing25.qml
        imports/AutoImportTarget.2.5/qmldir
    )
endif()

set_source_files_properties("shared/Slider.qml"
    PROPERTIES QT_RESOURCE_ALIAS "Slider.qml"
)

# Do re-evaluate on each import, please
set_source_files_properties("NotificationsUtils.js"
    PROPERTIES QT_QML_SKIP_QMLDIR_ENTRY FALSE)

qt_policy(SET QTP0001 NEW)
qt_policy(SET QTP0004 NEW)

qt_add_library(codegen_test_stringbuilder STATIC)
qt_autogen_tools_initial_setup(codegen_test_stringbuilder)

set_target_properties(codegen_test_stringbuilder PROPERTIES
    # We really want qmlcachegen here, even if qmlsc is available
    QT_QMLCACHEGEN_EXECUTABLE qmlcachegen
    QT_QMLCACHEGEN_ARGUMENTS --validate-basic-blocks
)

target_compile_definitions(codegen_test_stringbuilder PRIVATE
    -DGENERATED_CPP_FOLDER="${CMAKE_CURRENT_BINARY_DIR}/.rcc/qmlcache"
    QT_USE_QSTRINGBUILDER
)

qt6_add_qml_module(codegen_test_stringbuilder
    URI StringBuilderTestTypes
    SOURCES
        writableVariantMap.h
    QML_FILES
        writeVariantMap.qml
    OUTPUT_DIRECTORY StringBuilderTestTypes
    __QT_INTERNAL_DISAMBIGUATE_QMLDIR_RESOURCE
)

qt_autogen_tools_initial_setup(codegen_test_stringbuilderplugin)

qt_add_library(codegen_test_module STATIC)
qt_autogen_tools_initial_setup(codegen_test_module)

set_target_properties(codegen_test_module PROPERTIES
    # We really want qmlcachegen here, even if qmlsc is available
    QT_QMLCACHEGEN_EXECUTABLE qmlcachegen
    QT_QMLCACHEGEN_ARGUMENTS --validate-basic-blocks
)



target_compile_definitions(codegen_test_module PUBLIC
    -DGENERATED_CPP_FOLDER="${CMAKE_CURRENT_BINARY_DIR}/.rcc/qmlcache"
    -DQT_NO_CAST_FROM_ASCII
)

qt6_add_qml_module(codegen_test_module
    VERSION 1.5
    URI TestTypes
    IMPORT_PATH "${CMAKE_CURRENT_SOURCE_DIR}/imports/" "${CMAKE_CURRENT_BINARY_DIR}/shared_imports/"
    DEPENDENCIES
        ${qml_module_dependencies}
    SOURCES
        ${cpp_sources}
    QML_FILES
        ${qml_files}
    RESOURCES
        ${resource_files}
    OUTPUT_DIRECTORY TestTypes # Make sure tst_qmlcachegen doesn't see our output
    __QT_INTERNAL_DISAMBIGUATE_QMLDIR_RESOURCE
)

# we want the generated C++ code to be warning free
if(MSVC)
    # intentionally empty, no easy way to have a higher warning level
    # without causing a warning about overriding the level
else()
    # assumption: everything that's not MSVC handles Wall and Wextra
    target_compile_options(codegen_test_module PRIVATE -Wall -Wextra)
    # TODO: this should be enabled everywhere, but MSVC in CI seems to ignore the pragma
    # which silences divide by 0 warnings...
    set_property(TARGET codegen_test_module
                 PROPERTY COMPILE_WARNING_AS_ERROR ON
    )
endif()


target_link_libraries(codegen_test_module PRIVATE Qt6::QmlPrivate)

if(${CMAKE_VERSION} GREATER_EQUAL "3.19.0")
    qt_target_qml_sources(codegen_test_module
        QML_FILES extra2/extra.qml
    )
else()
    target_compile_definitions(codegen_test_module PUBLIC
        -DVERY_OLD_CMAKE=1
    )
endif()

add_dependencies(codegen_test_module ${cmake_target_dependencies} cpp_shadows_qml_test_module)

qt_autogen_tools_initial_setup(codegen_test_moduleplugin)


if(OHOS) # QTBUG-147585 (OpenHarmony)
    return()
endif()

qt_add_library(codegen_test_module_verify STATIC)
qt_autogen_tools_initial_setup(codegen_test_module_verify)

set_target_properties(codegen_test_module_verify PROPERTIES
    # We really want qmlcachegen here, even if qmlsc is available
    QT_QMLCACHEGEN_EXECUTABLE qmlcachegen
    QT_QMLCACHEGEN_ARGUMENTS --validate-basic-blocks
)


qt6_add_qml_module(codegen_test_module_verify
    VERSION 1.5
    URI TestTypes
    IMPORT_PATH "${CMAKE_CURRENT_SOURCE_DIR}/imports/" "${CMAKE_CURRENT_BINARY_DIR}/shared_imports/"
    DEPENDENCIES
        ${qml_module_dependencies}
    SOURCES
        ${cpp_sources}
    QML_FILES
        ${qml_files}
    RESOURCES
        ${resource_files}
    OUTPUT_DIRECTORY verify/TestTypes # Make sure tst_qmlcachegen doesn't see our output
    TARGET_PATH verify/TestTypes      # Different target path to avoid resource file name clashes
    __QT_INTERNAL_DISAMBIGUATE_QMLDIR_RESOURCE
)

target_link_libraries(codegen_test_module_verify PRIVATE Qt::QmlPrivate)

add_dependencies(codegen_test_module_verify ${cmake_target_dependencies} cpp_shadows_qml_test_module)

qt_autogen_tools_initial_setup(codegen_test_module_verifyplugin)


qt_internal_add_test(tst_qmlcppcodegen_verify
    SOURCES
        tst_qmlcppcodegen_verify.cpp
)

add_dependencies(tst_qmlcppcodegen_verify codegen_test_module codegen_test_module_verify)

set(a_files "")
set(b_files "")

foreach(qml_file IN LISTS qml_files)
    string(REGEX REPLACE "\\.\\.[/\\\\]" "_" compiled_file "${qml_file}")
    string(REGEX REPLACE "\\.(js|mjs|qml)$" "_\\1" compiled_file "${compiled_file}")
    string(REGEX REPLACE "[$#?/ ]+" "_" compiled_file "${compiled_file}")

    list(APPEND
        a_files
        "${CMAKE_CURRENT_BINARY_DIR}/.rcc/qmlcache/codegen_test_module_${compiled_file}.cpp")

    list(APPEND
        b_files
        "${CMAKE_CURRENT_BINARY_DIR}/.rcc/qmlcache/codegen_test_module_verify_${compiled_file}.cpp")
endforeach()

qt_add_resources(tst_qmlcppcodegen_verify "a"
    PREFIX
        "/a"
    FILES
        ${a_files}
    BASE
        "${CMAKE_CURRENT_BINARY_DIR}/.rcc/qmlcache/"
)

qt_add_resources(tst_qmlcppcodegen_verify "b"
    PREFIX
        "/b"
    FILES
        ${b_files}
    BASE
        "${CMAKE_CURRENT_BINARY_DIR}/.rcc/qmlcache/"
)
