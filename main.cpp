#include <clang/Frontend/ASTUnit.h>
#include <clang/Tooling/Tooling.h>
#include <cstdio>
#include <llvm/Support/MemoryBuffer.h>

using std::printf;

static void print_stmt(const clang::Stmt *node, int depth) {
  if (!node) {
    return;
  }

  using namespace clang;

  if (auto *cast = llvm::dyn_cast<ImplicitCastExpr>(node)) {
    print_stmt(cast->getSubExpr(), depth);
    return;
  }

  printf("%*s", depth * 2, "");

  switch (node->getStmtClass()) {
  case Stmt::BinaryOperatorClass: {
    auto *op = llvm::cast<BinaryOperator>(node);
    printf("BinaryOperator %s\n", op->getOpcodeStr().data());
    break;
  }

  case Stmt::DeclRefExprClass: {
    auto *ref = llvm::cast<DeclRefExpr>(node);
    printf("DeclRefExpr %s\n", ref->getDecl()->getNameAsString().c_str());
    break;
  }

  default:
    printf("%s\n", node->getStmtClassName());
  }

  for (const Stmt *child : node->children()) {
    print_stmt(child, depth + 1);
  }
}

int main(int argc, char **argv) {
  if (argc != 2) {
    fprintf(stderr, "Usage: %s input.c\n", argv[0]);
    return 1;
  }

  auto source = llvm::MemoryBuffer::getFile(argv[1]);
  if (!source) {
    fprintf(stderr, "%s: %s\n", argv[1], source.getError().message().c_str());
    return 1;
  }

  auto ast = clang::tooling::buildASTFromCodeWithArgs(
      (*source)->getBuffer(), {"-xc", "-std=c17"}, argv[1]);
  if (!ast || ast->getDiagnostics().hasErrorOccurred()) {
    return 1;
  }

  auto &ctx = ast->getASTContext();
  for (auto *decl : ctx.getTranslationUnitDecl()->decls()) {
    if (!ctx.getSourceManager().isInMainFile(decl->getLocation())) {
      continue;
    }

    auto *func = llvm::dyn_cast<clang::FunctionDecl>(decl);
    if (!func || !func->doesThisDeclarationHaveABody()) {
      continue;
    }

    printf("FunctionDecl %s\n", func->getNameAsString().c_str());
    for (auto *param : func->parameters()) {
      printf("  ParmVarDecl %s\n", param->getNameAsString().c_str());
    }

    print_stmt(func->getBody(), 1);
  }
}
