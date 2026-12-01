# Logger

## Tested Compilers / IDE
- MSVC / Visual Studio 2026

## Properties
- C++23
- Modules-based
- Thread-safe
- Flexible
- Not cross-platform (OS: Windows only)
- Uses `std::format`
- No dependencies

## Queue
- Each `Logger` class instance has its own `Queue` object as a member.
- A queue can be **Bound** or **Unbound**.
- The queue takes a **capacity** argument.

## Outputs
- Currently, three thread-safe output types are implemented 
- (class-based on `std::string` output type):
  - **File**
  - **Console**
  - **Debug** (calls `OutputDebugStringA` from the Windows API)

# Entries
- **Entries** are classes that inherit from the `Entry` base class.  
  These classes are used as Mixins types for the `Logger` class.
- Each `Entry` has a property specifying whether it will be forwarded  
  to the `Logger`'s `Queue` or output directly by the calling thread.
- Currently implemented entry types:
  - **ErrorEntry** class (`error` member function)
  - **InfoEntry** class (`info` member function) 
  - **LinesEntry** class (`lines` member function)
  - **SequenceEntry** class (`sequence` member function)
  - **SuccessEntry** class (`success` member function)
  - **TraceEntry** class (`trace` member function)
  - **WarningEntry** class (`warning` member function)
  - **BytesEntry** class (`bytes` member function)

- You can create new `Entry` classes as needed.

# Fields
- **Fields** are classes used as Mixins types for the `Entry` classes.  
- Currently implemented field types:
  - **LocationField**
  - **LoggerNameField**
  - **MessageField**
  - **ThreadIDField**
  - **TimePointField**
  - **TypeField**
  - **ErrorCodeField**

- You can create new `Field` classes as needed.

# PaddingProperty
- **PaddingProperty** is a class used as a parent type for the `Field` classes.  
- This property controls the padding of the current field.

# VTSequence
- **VTSequence** is a class used as a parent type for the `Field` classes.  
- This property controls the visual style of the current field in the console window only.

# Exception
- The Logger library uses the `Exception` class when throwing exceptions.
- **Cases where `Exception` can be thrown (caused by user code):**

  - Calling an `XEntry` class function that takes an `(auto&& message)` argument  
    with a `nullptr const char*` value.

  - Calling the `BytesEntry` class function that takes a `(const void* address)` argument  
    with a `nullptr` address.

  - An exception will be thrown if you try to create more than one instance of  
    `ConsoleStringOutput`. Only a single instance can exist at a time.  
    You may destroy the current instance and create another later,  
    but only one can be active simultaneously.

  - An exception will be thrown if you try to create more than one instance of  
    `DebugStringOutput`. Only a single instance can exist at a time.  
    You may destroy the current instance and create another later,  
    but only one can be active simultaneously.

  - Multiple instances of `FileStringOutput` can be created freely.

# Known bugs
- Due to the use of C++ modules, which are a new and incomplete feature in MSVC,
- the line of code paths.erase(finalPath); in the File::~File() method can cause a runtime
- error when this project is referenced by another project. This issue can occur in the 
- dependent project in both Debug and Release modes.
