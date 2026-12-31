// Test-only minimal rendering interface, not production SwiftUI.
// Real Storage.swift code uses Foundation.UserDefaults; graph/UI is not exercised.
import Foundation
public protocol DynamicProperty {}
public struct Binding<Value> {
    let get: () -> Value
    let set: (Value) -> Void
    public init(get: @escaping () -> Value, set: @escaping (Value) -> Void) { self.get=get;self.set=set }
    public var wrappedValue: Value { get { get() } nonmutating set { set(newValue) } }
}
final class TestRuntime { var changes = 0; func markDirty(_ node: _ViewNode?) { changes += 1 } }
final class _ViewNode { var runtime: TestRuntime? }
struct EnvironmentValues { var viewNode: _ViewNode?; var identity=0; var isEnabledForControls=true; var onSubmit:(()->Void)?=nil }
struct _Binder { let env: EnvironmentValues }
protocol _PDBindable { func _bind(_ b: _Binder) }
// Signatures required to exercise ProgressView's source-level initializer.
// This checks initializer dispatch and state only, not actual rendering/localization.
public protocol View {}
protocol _PDPrimitive {}
class _Node {}
final class _EmptyNode: _Node {}
struct _LabelNode: Equatable { let title: String }
func _makeNodes<T: View>(_ view: T, _ env: EnvironmentValues) -> [_Node] { [] }
public struct EmptyView: View {}
public struct LocalizedStringKey: ExpressibleByStringLiteral { let key: String; var string:String { key }; public init(stringLiteral value: String) { key=value }; public init(_ value: String) { key=value } }
public struct Text: View { let text: String; let localized: Bool; struct Run { let s:String }; var runs:[Run] { [Run(s:text)] }
    public init(_ value: LocalizedStringKey) { text=value.key;localized=true }
    public init<T: StringProtocol>(_ value: T) { text=String(value);localized=false }
}
@resultBuilder public enum ViewBuilder {
    public static func buildBlock<V: View>(_ v: V) -> V { v }
}

// Test-only AppKit adapter seam; real TextField._nodes creates and populates the spec.
struct _Prop { var w: CGFloat? }
struct _ControlSpec { var key=0; var kind:Int32=0; var text=""; var placeholder=""; var enabled=true; var textAction:((String)->Void)?; var submit:(()->Void)? }
final class _ControlNode: _Node {
    let spec:_ControlSpec
    init(_ s:_ControlSpec,size:@escaping (_Prop)->CGSize) { spec=s }
}
func _controlSize(_ kind:Int32,_ title:String)->CGSize { CGSize(width:100,height:20) }
