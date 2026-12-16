# API guidelines

<!-- BEGIN SHARED API GUIDELINES -->
## Shared API rules

This section is copied unchanged across the first-party source repositories.
Rules specific to this repository follow it.

### Publish the intended contract

An exported API represents a stable concept, not the current folder layout or
backend implementation. Choose the smallest declaration that lets a caller use
the concept correctly.

Do not publish a temporary name, signature, record, or package boundary when the
intended shape is already known. If a declaration must remain provisional, state
its current limitation, the kind of change expected, and what callers must not
rely on. Do not use an issue or milestone as that explanation.

### Use consistent names

| Category | Convention |
| --- | --- |
| C++ module | lowercase dotted name |
| C++ namespace | lowercase `snake_case` |
| Exported type, enum value, function, or method | `PascalCase` |
| Abstract interface | `I` + `PascalCase` |
| Public aggregate field | `PascalCase` |
| Private member or helper | `_camelCase` |
| Local or parameter | `lowerCamelCase` |
| File or directory | `snake_case` |

Use the domain noun that tells a reader what a value represents. Avoid generic
names such as `Config`, `Data`, `Info`, `Manager`, `Helper`, or `Utility`.

Use these suffixes consistently:

- `Settings` for policy retained across operations;
- `Desc` for complete input to one create, build, or execute operation;
- `Params` for domain or mathematical values used by a computation;
- `State` for mutable values with an explicit lifecycle;
- `Snapshot` for immutable values observed at one time;
- `Configuration` for a named selection of already-defined interchangeable parts.

A private function name must state its concrete operation and any important state
it changes. Do not hide mutation behind vague verbs such as `prepare`, `process`,
`handle`, or `update` when the signature does not expose the result.

### Prefer explicit values and ownership

Use brace initialization for every C++ variable and object. Keep `=` for
assignment, aliases, default arguments, enum values, and deleted or defaulted
functions. Use designated initializers for descriptor and schema aggregates.

Use a value type when data has no hidden lifetime or invariant. Use a class when
it protects an invariant, owns behavior, or manages a resource. A function takes
at most three parameters; more go in one descriptor value, filled with designated
initializers at the call. Do not add a field without a concrete use.

A record that packs several values into one number is a bit-field struct whose
name ends with `Packed`. When C++ and a shader both use it, it lives in one
header both include, so its layout has one source. Code reads its fields by name.
Pack only where room is scarce; elsewhere use a typed record. A field of
independent yes/no bits ends with `Flags`.

Use RAII and standard smart pointers for ownership. Do not use raw `new` or
`delete`; make an owned object with `std::make_unique`. When a factory must be
the only way to build its object, make the constructor private and return the
object by value, in `std::expected`. A class that hides its parts behind
`struct Impl;` keeps them in a value that owns one object on the heap, such as
C++26 `std::indirect`, never in a `std::unique_ptr`: the parts keep their
addresses when the object moves, so it can be returned by value, and a const
object gives only const parts. Declare one `public` section first and one
`private` section last, which holds `struct Impl;`, the private constructor and
the member. Where the object must live on the heap anyway, as when it is shared,
the factory may instead return the pointer and use the passkey idiom: the
constructor is public but takes a private `PassKey` type whose default
constructor is `explicit`, so only the class can make one. Code built without exceptions that
must report a failed allocation instead passes `new (std::nothrow)` straight
into the `std::unique_ptr` and checks it. Use references for required borrowed objects and plain pointers only
when null is meaningful. A required borrowed object kept in a field is a
`std::reference_wrapper`, never a pointer documented as never null. Use `std::span` for synchronous borrowed contiguous sequences.
Use `T&&` only when the callee takes ownership. A parameter the callee keeps or
moves from is `T&&`, never `T` by value, unless `T` is trivially copyable: moving
such a type only copies it, so it is taken by value. A caller that keeps its own
value copies it explicitly, as `T{value}` or `auto{value}`, so every copy shows
where it is made.

Return `std::expected<T, E>` for recoverable C++ failures. Use a domain
`enum class` when one module owns the closed failure set, or a stable typed token
when several modules may add failures. Do not return bare strings or untyped
integers as errors. Contain third-party exceptions at the integration boundary
and translate them before they cross a project API.

Validate externally chosen counts, sizes, offsets, strides, and arithmetic before
allocation, mapping, or copying.

### Keep contracts cohesive

A package should have one reason to change, and so should each file in it: one
type, or one group of functions that change together. Split a responsibility when
the new part has a different lifecycle, forms a useful contract, or keeps a
volatile dependency from moving inward. Do not split cohesive implementation
steps merely to shorten a file. Shared code is a module, not a header, unless a
non-C++ consumer such as a shader must read it.

A package's build takes every source file in its folder, so adding a file never
changes the build. The build changes only when a package is added.

An interface lives with the stable concept that owns the contract. Avoid generic
packages named `types`, `interfaces`, `common`, `helpers`, `utilities`, or
`adapters`. Use inheritance only for a real runtime boundary; otherwise prefer
composition, tagged values, or variants.

Never add behaviour to a class by inheriting it. A class inherits only interfaces:
no data, and no method with a body, not even an empty default. A capability that
some implementations lack is its own interface, which those implementations do
not have; it is never a default method. Split an interface whose methods serve
different callers into one interface per role. Add behaviour by composition: a
static decorator, a template that wraps a type and costs what the type costs, a
strategy, or a behaviour the class holds.

```cpp
// A source implements the roles it has. One that cannot seek does not
// implement ISeekable, instead of refusing from a default Seek.
class FileSource final : public IReader, public ISeekable { ... };
class PipeSource final : public IReader { ... };
```

Name an interface or a concept by the capability it adds, never by what a caller
uses it for: `IResettable`, not `IContactState`; `IReadable`, not `IConfigSource`.
What the capability is used for is said by the type that implements it and by the
code that calls it. Before writing a new one, look for an interface that already
names the capability and reuse it.

Dependencies point toward stable contracts. Platform, framework, backend, and
transport types stay inside their integration boundary unless the public contract
is specifically about that external system.

### Document the public API

Start every C or C++ source with a `{file}` and `{brief}` block that states its
responsibility and the nearest work outside it. Document every exported type,
enum value, aggregate field, function, and public method at its declaration.

Write from the caller's point of view. State units, valid ranges, ownership,
lifetime, mutation, call order, synchronization, and failure behavior when they
matter. Use short sentences and ordinary words. Say what a thing does and what
its caller must do, then stop: cut every sentence a reader would not miss.

Use `{brief}`, `{param name}`, `{tparam name}`, `{returns}`, `{note}`,
`{warning}`, `{pre}`, and `{post}`. A field description stays on the same line
after `///<` when it is short.

### Keep changes reviewable

Use the repository formatter and static-analysis configuration. Do not hand-format
around them. Never edit generated files by hand.

Choose between designs by the work each does in every use case: count reads,
writes, passes and allocations first, and take the one that does least. Measure
to confirm, or to decide only when counting leaves a real doubt.

A public signature, exported value, error, ownership rule, or package-boundary
change requires corresponding documentation and contract-test review. Add no
dependency, abstraction, fallback path, or compatibility layer without a concrete
current requirement.
<!-- END SHARED API GUIDELINES -->

The public API uses C++23 named modules and is compiled with its consumer.

Follow the C++ Core Guidelines unless a rule below provides a more specific
LightIHI contract.

- Use fixed-width integers for stable identities and enum storage.
- Exceptions stay disabled.
- Give every recoverable error a stable diagnostic message. Never discard an
  error behind a generic failure message.
- Keep allocation and concrete platform objects behind the source interface.
- Report absent device features as absent. Do not synthesize them.
- Use Swift for Apple framework capture when Swift exposes the required API.
- Keep Apple framework objects outside C++ module contracts and shared delivery code.
