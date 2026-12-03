// =================================
// Copyright (c) 2026 Seppo Laakko
// Distributed under the MIT license
// =================================

export module otava.symbols.scope;

import std;
import soul.ast.span;
import otava.symbols.lookup;
import otava.symbols.id;

export namespace otava::symbols {

class Symbol;
class Module;
class Context;
class NamespaceSymbol;
class ContainerSymbol;
class ClassGroupSymbol;
class FunctionGroupSymbol;
class ConceptGroupSymbol;
class VariableGroupSymbol;
class AliasGroupSymbol;
class TemplateParamGroupSymbol;
class UsingDeclarationScope;
class UsingDirectiveScope;
class ClassTemplateSpecializationSymbol;
class Writer;
class Reader;
class InstantiationScope;

enum class ScopeKind : std::uint8_t
{
    none, namespaceScope, templateDeclarationScope, classScope, enumerationScope, functionScope, arrayScope, blockScope, usingDeclarationScope, 
    usingDirectiveScope, instantiationScope
};

constexpr std::uint8_t ToUnderlying(ScopeKind scopeKind) { return std::uint8_t(scopeKind); }

enum class SymbolOffset : std::uint64_t {};

constexpr std::uint64_t ToUnderlying(SymbolOffset symbolOffset) { return std::uint64_t(symbolOffset); }

enum class SymbolGroupKind : std::uint8_t
{
    none = 0,
    functionSymbolGroup = 1 << 0,
    aliasSymbolGroup = 1 << 1,
    classSymbolGroup = 1 << 2,
    enumSymbolGroup = 1 << 3,
    templateParamSymbolGroup = 1 << 4,
    variableSymbolGroup = 1 << 5,
    namespaceSymbolGroup = 1 << 6,
    all = functionSymbolGroup | aliasSymbolGroup | classSymbolGroup | enumSymbolGroup | templateParamSymbolGroup | variableSymbolGroup | namespaceSymbolGroup
};

constexpr std::uint8_t ToUnderlying(SymbolGroupKind symbolGroupKind) { return std::uint8_t(symbolGroupKind); }

constexpr std::uint64_t symbolOffsetShift = 64 - 8;

constexpr std::uint64_t stringOffsetMask = 0xFFFFFFFFFFFFFFFFu >> 8;

constexpr std::uint64_t symbolGroupMask = 0x00000000000000FFu;

constexpr SymbolOffset MakeSymbolOffset(SymbolGroupKind symbolGroupKind, StringOffset stringOffset)
{
    return SymbolOffset((std::uint64_t(ToUnderlying(symbolGroupKind)) << symbolOffsetShift) | (std::uint64_t(ToUnderlying(stringOffset)) & stringOffsetMask));
}

constexpr SymbolGroupKind GetSymbolGroupKind(SymbolOffset symbolOffset)
{
    return SymbolGroupKind(std::uint8_t((ToUnderlying(symbolOffset) >> symbolOffsetShift) & symbolGroupMask));
}

constexpr StringOffset GetStringOffset(SymbolOffset symbolOffset)
{
    return StringOffset(std::uint32_t(ToUnderlying(symbolOffset) & stringOffsetMask));
}

std::string SymbolGroupStr(SymbolGroupKind group);

#ifdef OTAVA

SymbolGroupKind operator|(SymbolGroupKind left, SymbolGroupKind right) noexcept
{
    return SymbolGroupKind(ToUnderlying(left) | ToUnderlying(right));
}

SymbolGroupKind operator&(SymbolGroupKind left, SymbolGroupKind right) noexcept
{
    return SymbolGroupKind(ToUnderlying(left) & ToUnderlying(right));
}

SymbolGroupKind operator~(SymbolGroupKind kind) noexcept
{
    return SymbolGroupKind(~ToUnderlying(kind));
}

#else

constexpr SymbolGroupKind operator|(SymbolGroupKind left, SymbolGroupKind right) noexcept
{
    return SymbolGroupKind(ToUnderlying(left) | ToUnderlying(right));
}

constexpr SymbolGroupKind operator&(SymbolGroupKind left, SymbolGroupKind right) noexcept
{
    return SymbolGroupKind(ToUnderlying(left) & ToUnderlying(right));
}

constexpr SymbolGroupKind operator~(SymbolGroupKind kind) noexcept
{
    return SymbolGroupKind(~ToUnderlying(kind));
}

#endif

std::vector<SymbolGroupKind> SymbolGroupKindstoSymbolGroupKindVec(SymbolGroupKind symbolGroupKinds);

std::string ScopeKindStr(ScopeKind kind);

void SetCompileEnded();
void ResetCompileEnded();

class Scope
{
public:
    Scope(Module* module_) noexcept;
    virtual ~Scope();
    inline Module* GetModule() const noexcept { return module; }
    inline void ResetModule() { module = nullptr; }
    inline ScopeKind Kind() const noexcept { return kind; }
    inline bool IsInstantiationScope() const noexcept { return kind == ScopeKind::instantiationScope; }
    inline void SetKind(ScopeKind kind_) noexcept { kind = kind_; }
    inline bool IsReadOnly() const noexcept { return readOnly; }
    inline bool IsGlobal() const noexcept { return global; }
    inline void SetGlobal() noexcept { global = true; }
    void Install(Symbol* symbol, Context* context);
    void Uninstall(Symbol* symbol);
    Symbol* Lookup(const std::string& name, SymbolGroupKind symbolGroupKind, ScopeLookup scopeLookup, const soul::ast::FullSpan& fullSpan,
        Context* context, LookupFlags flags);
    inline bool IsBlockScope() const noexcept { return kind == ScopeKind::blockScope; }
    inline bool IsClassScope() const noexcept { return kind == ScopeKind::classScope; }
    inline bool IsNamespaceScope() const noexcept { return kind == ScopeKind::namespaceScope; }
    inline bool IsTemplateDeclarationScope() const noexcept { return kind == ScopeKind::templateDeclarationScope; }
    virtual Scope* GroupScope(Context* context) noexcept;
    virtual Scope* SymbolScope(Context* context) noexcept;
    virtual Scope* SpecializationScope(Context* context);
    virtual std::string FullName(Context* context) const = 0;
    virtual bool IsContainerScope() const noexcept { return false; }
    virtual Scope* GetClassScope(Context* context) const noexcept;
    virtual Scope* GetNamespaceScope(Context* context) const noexcept;
    virtual Symbol* GetSymbol() noexcept;
    virtual ClassTemplateSpecializationSymbol* GetClassTemplateSpecialization(std::set<Scope*>& visited) const;
    virtual void Lookup(const std::string& name, SymbolGroupKind symbolGroupKinds, ScopeLookup scopeLookup, LookupFlags flags,
        std::vector<Symbol*>& symbols, std::set<const Scope*>& visited, Context* context);
    virtual int AddSymbol(Symbol* symbol, const soul::ast::FullSpan& fullSpan, Context* context);
    virtual void RemoveSymbol(int index);
    virtual const std::vector<Scope*>& ParentScopes(Context* context);
    virtual void AddParentScope(Scope* parentScope_);
    virtual void RemoveParentScope(Scope* parentScope);
    virtual void PushParentScope(Scope* parentScope);
    virtual void PopParentScope();
    virtual bool HasParentScope(const Scope* parentScope) const noexcept { return false; }
    virtual void ClearParentScopes();
    virtual void AddBaseScope(Scope* baseScope, const soul::ast::FullSpan& fullSpan, Context* context);
    virtual void AddUsingDeclaration(Symbol* usingDeclaration, const soul::ast::FullSpan& fullSpan, Context* context);
    virtual void AddUsingDirective(NamespaceSymbol* ns, const soul::ast::FullSpan& fullSpan, Context* context);
    virtual NamespaceSymbol* GetOrInsertNamespace(const std::string& name, const soul::ast::FullSpan& fullSpan, Context* context);
    virtual ClassGroupSymbol* GetOrInsertClassGroup(const std::string& name, const soul::ast::FullSpan& fullSpan, Context* context);
    virtual FunctionGroupSymbol* GetOrInsertFunctionGroup(const std::string& name, const soul::ast::FullSpan& fullSpan, Context* context);
    virtual VariableGroupSymbol* GetOrInsertVariableGroup(const std::string& name, const soul::ast::FullSpan& fullSpan, Context* context);
    virtual AliasGroupSymbol* GetOrInsertAliasGroup(const std::string& name, const soul::ast::FullSpan& fullSpan, Context* context);
    virtual TemplateParamGroupSymbol* GetOrInsertTemplateParamGroup(const std::string& name, const soul::ast::FullSpan& fullSpan, Context* context);
    void Read();
    const std::unordered_map<SymbolOffset, SymbolId>& SymbolIdMap() const noexcept;
    virtual void Write(Writer& writer);
    virtual void Read(Reader& reader);
    void AddContainerScope(Scope* containerScope);
    void RemoveContainerScope(Scope* containerScope);
private:
    Module* module;
    bool readOnly;
    ScopeKind kind;
    std::unordered_map<SymbolOffset, SymbolId> symbolIdMap;
    std::unordered_map<SymbolOffset, ModuleSymbolId> moduleSymbolIdMap;
    bool read;
    bool global;
    bool destructing;
    std::vector<Scope*> containerScopes;
};

class ContainerScope : public Scope
{
public:
    ContainerScope(Module* module_) noexcept;
    ~ContainerScope();
    const std::vector<Scope*>& ParentScopes(Context* context) override;
    std::vector<Scope*> BaseScopes(Context* context);
    void AddParentScope(Scope* parentScope) override;
    void RemoveParentScope(Scope* parentScope) override;
    void PushParentScope(Scope* parentScope) override;
    void PopParentScope() override;
    void ClearParentScopes() override;
    bool IsContainerScope() const noexcept override { return true; }
    Scope* GetClassScope(Context* context) const noexcept override;
    Scope* GetNamespaceScope(Context* context) const noexcept override;
    void AddBaseScope(Scope* baseScope, const soul::ast::FullSpan& fullSpan, Context* context) override;
    Symbol* GetSymbol() noexcept override;
    Scope* SpecializationScope(Context* context) override;
    ClassTemplateSpecializationSymbol* GetClassTemplateSpecialization(std::set<Scope*>& visited) const override;
    ContainerSymbol* GetContainerSymbol() const noexcept;
    void SetContainerSymbol(ContainerSymbol* containerSymbol_) noexcept;
    void AddUsingDeclaration(Symbol* usingDeclaration, const soul::ast::FullSpan& fullSpan, Context* context) override;
    void AddUsingDirective(NamespaceSymbol* ns, const soul::ast::FullSpan& fullSpan, Context* context) override;
    std::string FullName(Context* context) const override;
    void Lookup(const std::string& name, SymbolGroupKind symbolGroupKinds, ScopeLookup scopeLookup, LookupFlags flags,
        std::vector<Symbol*>& symbols, std::set<const Scope*>& visited, Context* context) override;
    int AddSymbol(Symbol* symbol, const soul::ast::FullSpan& fullSpan, Context* context) override;
    void RemoveSymbol(int index) override;
    NamespaceSymbol* GetOrInsertNamespace(const std::string& name, const soul::ast::FullSpan& fullSpan, Context* context) override;
    ClassGroupSymbol* GetOrInsertClassGroup(const std::string& name, const soul::ast::FullSpan& fullSpan, Context* context) override;
    FunctionGroupSymbol* GetOrInsertFunctionGroup(const std::string& name, const soul::ast::FullSpan& fullSpan, Context* context) override;
    VariableGroupSymbol* GetOrInsertVariableGroup(const std::string& name, const soul::ast::FullSpan& fullSpan, Context* context) override;
    AliasGroupSymbol* GetOrInsertAliasGroup(const std::string& name, const soul::ast::FullSpan& fullSpan, Context* context) override;
    TemplateParamGroupSymbol* GetOrInsertTemplateParamGroup(const std::string& name, const soul::ast::FullSpan& fullSpan, Context* context) override;
    bool HasParentScope(const Scope* parentScope) const noexcept override;
    void Write(Writer& writer) override;
    void Read(Reader& reader) override;
    void AddInstantiationScope(InstantiationScope* instantiationScope);
    void RemoveInstantiationScope(InstantiationScope* instantiationScope);
private:
    std::vector<Scope*> parentScopes;
    std::vector<Scope*> baseScopes;
    std::vector<Scope*> pscopes;
    UsingDeclarationScope* usingDeclarationScope;
    ContainerSymbol* containerSymbol;
    std::vector<UsingDirectiveScope*> usingDirectiveScopes;
    std::vector<std::unique_ptr<Scope>> scopes;
    bool parentScopePushed;
    bool destructing;
    std::vector<InstantiationScope*> instantiationScopes;
    mutable bool parentScopesComputed;
};

class UsingDeclarationScope : public Scope
{
public:
    UsingDeclarationScope(Module* module_, ContainerScope* parentScope_) noexcept;
    std::string FullName(Context* context) const override;
    void Lookup(const std::string& name, SymbolGroupKind symbolGroupKind, ScopeLookup scopeLookup, LookupFlags flags,
        std::vector<Symbol*>& symbols, std::set<const Scope*>& visited, Context* context) override;
private:
    ContainerScope* parentScope;
};

class UsingDirectiveScope : public Scope
{
public:
    UsingDirectiveScope(Module* module_) noexcept;
    UsingDirectiveScope(Module* module_, NamespaceSymbol* ns_) noexcept;
    void Lookup(const std::string& name, SymbolGroupKind symbolGroupKind, ScopeLookup scopeLookup, LookupFlags flags,
        std::vector<Symbol*>& symbols, std::set<const Scope*>& visited, Context* context) override;
    std::string FullName(Context* context) const override;
    NamespaceSymbol* Ns() const;
    void Write(Writer& writer) override;
    void Read(Reader& reader) override;
private:
    NamespaceSymbol* ns;
    SymbolId nsId;
};

class InstantiationScope : public Scope
{
public:
    InstantiationScope(Module* module_, Scope* parentScope_) noexcept;
    ~InstantiationScope();
    std::string FullName(Context* context) const override;
    Scope* GroupScope(Context* context) noexcept override;
    Scope* SymbolScope(Context* context) noexcept override;
    Scope* GetClassScope(Context* context) const noexcept override;
    Scope* GetNamespaceScope(Context* context) const noexcept override;
    ClassTemplateSpecializationSymbol* GetClassTemplateSpecialization(std::set<Scope*>& visited) const override;
    void Lookup(const std::string& id, SymbolGroupKind symbolGroupKind, ScopeLookup scopeLookup, LookupFlags flags,
        std::vector<Symbol*>& symbols, std::set<const Scope*>& visited, Context* context) override;
    void PushParentScope(Scope* parentScope) override;
    void PopParentScope() override;
    void RemoveParentScope(Scope* parentScope) override;
    bool HasParentScope(const Scope* parentScope) const noexcept override;
private:
    std::vector<Scope*> parentScopes;
    bool destructing;
};

Scope* MakeScope(Module* module, ScopeKind scopeKind, ContainerScope* parentScope);

class Scopes
{
public:
    Scopes();
    void AddScope(Scope* scope);
    inline const std::vector<Scope*>& GetScopes() const noexcept { return scopes; }
private:
    std::vector<Scope*> scopes;
};

std::vector<std::string> GetContainerNames(Symbol* symbol, Context* context);

struct ParentScopeCleaner
{
    ParentScopeCleaner(Scope* scope_) : scope(scope_) {}
    ~ParentScopeCleaner() { scope->ClearParentScopes(); }
    Scope* scope;
};

struct ParentScopeAdder
{
    ParentScopeAdder(Scope* scope_, Scope* parentScope) : scope(scope_) { if (parentScope != scope) scope->PushParentScope(parentScope); else scope = nullptr; }
    ~ParentScopeAdder() { if (scope) scope->PopParentScope(); }
    Scope* scope;
};

} // namespace otava::symbols
