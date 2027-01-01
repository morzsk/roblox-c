#include <clang/Frontend/ASTUnit.h>
#include <clang/Tooling/Tooling.h>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <llvm/Support/MemoryBuffer.h>
#include <string>

using namespace clang;

static bool emit_decl(const Decl *decl, std::string &out, unsigned depth);

static bool emit_expr(const Expr *node, std::string &out) {
  switch (node->getStmtClass()) {
  case Stmt::IntegerLiteralClass: {
    const auto &value = llvm::cast<IntegerLiteral>(node)->getValue();
    if (value.getActiveBits() > 53) {
      return false;
    }
    out += std::to_string(value.getZExtValue());
    return true;
  }
  case Stmt::ImplicitCastExprClass: {
    auto *cast = llvm::cast<ImplicitCastExpr>(node);
    return cast->getCastKind() == CK_LValueToRValue &&
           emit_expr(cast->getSubExpr(), out);
  }
  case Stmt::DeclRefExprClass: {
    auto *decl = llvm::dyn_cast<VarDecl>(llvm::cast<DeclRefExpr>(node)->getDecl());
    if (!decl || !decl->hasLocalStorage()) {
      return false;
    }
    out += decl->getNameAsString();
    return true;
  }
  default:
    return false;
  }
}

static bool emit_stmt(const Stmt *node, std::string &out, unsigned depth) {
  switch (node->getStmtClass()) {
  case Stmt::CompoundStmtClass: {
    auto *body = llvm::cast<CompoundStmt>(node);
    if (depth > 0) {
      out.append(depth * 4, ' ');
      out += "do\n";
    }
    for (auto *stmt : body->body()) {
      if (!emit_stmt(stmt, out, depth + 1)) {
        return false;
      }
    }
    if (depth > 0) {
      out.append(depth * 4, ' ');
      out += "end\n";
    }
    return true;
  }
  case Stmt::DeclStmtClass: {
    for (auto *decl : llvm::cast<DeclStmt>(node)->decls()) {
      if (!emit_decl(decl, out, depth)) {
        return false;
      }
    }
    return true;
  }
  default:
    return false;
  }
}

static bool emit_decl(const Decl *decl, std::string &out, unsigned depth) {
  if (auto *var = llvm::dyn_cast<VarDecl>(decl)) {
    // TODO: Handle global, static, and extern variables separately.
    if (!var->hasLocalStorage()) {
      return var->isFileVarDecl();
    }

    out.append(depth * 4, ' ');
    out += "local " + var->getNameAsString();
    if (auto *init = var->getInit()) {
      out += " = ";
      if (!emit_expr(init, out)) {
        return false;
      }
    }
    out += "\n";
    return true;
  }

  auto *func = llvm::dyn_cast<FunctionDecl>(decl);
  if (!func || !func->doesThisDeclarationHaveABody()) {
    return true;
  }

  out += "function " + func->getNameAsString() + "(";
  for (unsigned i = 0; i < func->getNumParams(); ++i) {
    if (i > 0) {
      out += ", ";
    }
    out += func->getParamDecl(i)->getNameAsString();
  }
  out += ")\n";
  if (!emit_stmt(func->getBody(), out, 0)) {
    fprintf(stderr, "Unsupported function: %s\n",
            func->getNameAsString().c_str());
    return false;
  }
  out += "end\n";
  return true;
}

int main(int argc, char **argv) {
  if (argc != 3) {
    fprintf(stderr, "Usage: %s input.c output.lua\n", argv[0]);
    return 1;
  }

  auto source = llvm::MemoryBuffer::getFile(argv[1]);
  if (!source) {
    fprintf(stderr, "%s: %s\n", argv[1], source.getError().message().c_str());
    return 1;
  }

  auto ast = tooling::buildASTFromCodeWithArgs((*source)->getBuffer(),
                                               {"-xc", "-std=c17"}, argv[1]);
  if (!ast || ast->getDiagnostics().hasErrorOccurred()) {
    return 1;
  }

  std::string lua;
  for (auto *decl : ast->getASTContext().getTranslationUnitDecl()->decls()) {
    if (!emit_decl(decl, lua, 0)) {
      return 1;
    }
  }

  std::error_code error;
  if (lua.empty() || std::filesystem::equivalent(argv[1], argv[2], error)) {
    fprintf(stderr,
            "Expected a function definition and a separate output file\n");
    return 1;
  }

  std::ofstream file(argv[2]);
  file << lua;
  file.close();
  if (!file) {
    fprintf(stderr, "Failed to write %s\n", argv[2]);
    return 1;
  }
}
