import Foundation
func check(_ predicate: @autoclosure () -> Bool, _ message: String) {
    precondition(predicate(), message)
}
let suiteA = "PureDarwin.AppStorage.test."+UUID().uuidString
let suiteB = "PureDarwin.AppStorage.test."+UUID().uuidString
let a=UserDefaults(suiteName:suiteA)!
let b=UserDefaults(suiteName:suiteB)!
defer { a.removePersistentDomain(forName:suiteA); b.removePersistentDomain(forName:suiteB) }
let first=AppStorage<Bool>(wrappedValue:true,"flag",store:a)
let second=AppStorage<Bool>(wrappedValue:false,"flag",store:a)
check(first.wrappedValue,"true fallback")
check(!second.wrappedValue,"false fallback")
check(a.object(forKey:"flag")==nil,"read does not write")
first.wrappedValue=false
check(!first.wrappedValue && !second.wrappedValue,"stored false shared")
check(a.object(forKey:"flag") != nil && !a.bool(forKey:"flag"),"actual defaults")
second.projectedValue.wrappedValue=true
check(first.wrappedValue && second.wrappedValue,"binding writes shared storage")
let other=AppStorage<Bool>(wrappedValue:false,"flag",store:b)
check(!other.wrappedValue && b.object(forKey:"flag")==nil,"suite isolation")
a.removeObject(forKey:"flag")
check(first.wrappedValue && !second.wrappedValue,"remove restores separate fallbacks")
let string=AppStorage<String>(wrappedValue:"fallback","text",store:a)
check(string.wrappedValue=="fallback","generic unchanged")
string.wrappedValue="value"
check(a.string(forKey:"text")=="value","generic persisted")
let int=AppStorage<Int>(wrappedValue:42,"number",store:a)
int.wrappedValue=0
check(int.wrappedValue==0 && a.object(forKey:"number") != nil,"generic stored zero")
let runtime=TestRuntime(); let node=_ViewNode();node.runtime=runtime
first._bind(_Binder(env:EnvironmentValues(viewNode:node)))
first.wrappedValue=false
check(runtime.changes==1,"existing invalidation hook invoked in test harness")
let localized:LocalizedStringKey="Test.localized"
let progress=ProgressView<Text,EmptyView>(localized)
check(progress.label?.localized == true && progress.label?.text=="Test.localized" && progress.fraction==nil,"localized initializer dispatch")
let ordinary=ProgressView<Text,EmptyView>(String("literal"))
check(ordinary.label?.localized == false && ordinary.label?.text=="literal","String overload unchanged")
let determinate=ProgressView<EmptyView,EmptyView>(value:0.5,total:1.0)
check(determinate.fraction==0.5,"determinate progress unchanged")
var textValue="existing"
let binding=Binding(get:{textValue},set:{textValue=$0})
let title:LocalizedStringKey="Title"
let field=TextField<Text>(title,text:binding,prompt:Text(String("Prompt")))
check(field.placeholder=="Prompt","explicit prompt")
check(TextField<Text>(title,text:binding,prompt:nil).placeholder=="Title","nil prompt falls back")
check(TextField<Text>(title,text:binding,prompt:Text(String(""))).placeholder=="","empty prompt preserved")
var submitted=false
let nodeSpec=(field._nodes(EnvironmentValues(viewNode:nil,identity:7,isEnabledForControls:false,onSubmit:{submitted=true})).first as! _ControlNode).spec
check(nodeSpec.placeholder=="Prompt" && nodeSpec.text=="existing" && nodeSpec.key==7 && !nodeSpec.enabled,"control spec propagation")
nodeSpec.textAction?("updated")
check(textValue=="updated","real binding path")
nodeSpec.submit?()
check(submitted,"existing submit hook")
print("PASS: 21 storage and initializer assertions (real Foundation UserDefaults; UI adapter seam only)")
