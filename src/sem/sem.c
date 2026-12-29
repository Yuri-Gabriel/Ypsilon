#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "util/util.h"
#include "util/error.h"
#include "lex/queue.h"
#include "lex/token_types.h"
#include "sem/sem_types.h"
#include "sem/sem_const_types.h"
#include "sem/sem.h"

// --- Variável Global ---
static Queue* queue = NULL;

char* conditional_operators[] = {
    "==", "<=", ">=", "!", "&&", "||", "<", ">"
};

char* assigment_operators[] = {
    "+=", "-=", "*=", "/=", "^=", "="
};

char* arithmetic_operators[] = {
    "+", "-", "*", "/", "^"
};

// --- Navegação na Fila de Tokens ---

Token* peekToken(void) {
    if (queue == NULL || queue->first == NULL) return NULL;
    debug("[peekToken] Token value: %s", queue->first->value->value);
    return (Token*) queue->first->value;
}

Node* peekNode(void) {
    if (queue == NULL || queue->first == NULL) return NULL;
    debug("[peekNode] Node value: %s", queue->first->value->value);
    return (Node*) queue->first;
}

Node* consumeNode(void) {
    if (queue == NULL || queue->first == NULL) return NULL;
    
    Node* consumed = (Node*) queue->first;
    queue->first = queue->first->prev; 
    if(queue->first != NULL) {
        debug("[consumeNode] Node value: %s -> %s", consumed->value->value, queue->first->value->value);
    }
    
    return consumed;
}

Token* consumeToken(void) {
    if (queue == NULL || queue->first == NULL) return NULL;
    
    Token* consumed = (Token*) queue->first->value;
    queue->first = queue->first->prev; 
    if(queue->first != NULL) {
        debug("[consumeToken] Token value: %s -> %s", consumed->value, queue->first->value->value);
    }
    
    return consumed;
}

// --- Verificações ---

void verifyTokenAndWalk(char* token_str) {
    debug("Entry: verifyTokenAndWalk");
    Token* token = peekToken();
    //debug("[verifyTokenAndWalk] Token value: %s | value verified: %s", token->value, token_str);
    if (token == NULL || strcmp(token->value, token_str) != 0) {
        throwError(
            ERROR_MISSING_TOKEN, 
            token->line,
            ERRORS_TEXT[ERROR_MISSING_TOKEN], 
            token_str
        );
    }
    consumeToken();
    debug("Exit: verifyTokenAndWalk");
}

void verifySemiColon(void) {
    verifyTokenAndWalk(";");
}

// --- Ponto de Entrada da Análise ---

AstNodeProg* analyze(Queue* tokens) {
    queue = tokens;
    return build_ast_program();
}
// --- Construção dos Nós da AST ---

AstNodeProg* build_ast_program(void) {
    debug("Entry: build_ast_program");
    AstNodeProg* prog = (AstNodeProg*) malloc(sizeof(AstNodeProg));
    prog->stmts = NULL;
    prog->stmts_count = 0;

    AstNodeStmt* current_stmt = NULL;

    while (queue != NULL && queue->first != NULL) {
        AstNodeStmt* stmt = build_ast_statement();
        if (stmt == NULL) break;

        if (current_stmt == NULL) {
            current_stmt = stmt;
        } else {
            current_stmt->next = stmt;
            current_stmt = stmt;
        }

        prog->stmts_count++;
        prog->stmts = (AstNodeStmt**) realloc(prog->stmts, sizeof(AstNodeStmt*) * prog->stmts_count);
        prog->stmts[prog->stmts_count - 1] = stmt;
    }

    debug("Exit: build_ast_program");
    return prog;
}

AstNodeStmt* build_ast_statement(void) {
    debug("Entry: build_ast_statement");
    Token* token = peekToken();
    if (token == NULL) return NULL;

    AstNodeStmt* stmt = NULL;

    if (token->type == TYPE) {
        stmt = build_ast_assignment();
        verifySemiColon();
    } else if(token->type == IDENTIFIER) {
        stmt = build_ast_call_function_stmt();
        verifySemiColon();
    } else if (token->type == KEYWORD) {
        stmt = build_ast_flow_control();
    } 

    debug("Exit: build_ast_statement");
    return stmt;
}

AstNodeStmt* build_ast_flow_control(void) {
    debug("Entry: build_ast_flow_control");
    Token* token = peekToken();
    if (token == NULL) return NULL;
    
    if (strcmp(token->value, "if") == 0) {
        debug("Exit: build_ast_flow_control - if");
        return build_ast_if_stmt();
    } else if (strcmp(token->value, "while") == 0) {
        debug("Exit: build_ast_flow_control - while");
        return build_ast_while_stmt();
    } else if(strcmp(token->value, "function") == 0) {
        debug("Exit: build_ast_flow_control - function");
        return build_ast_define_function_stmt();
    } else if(strcmp(token->value, "return") == 0) {
        debug("Exit: build_ast_flow_control - return");
        return build_ast_return();
    }

    debug("Exit: build_ast_flow_control - NULL");
    return NULL;
}

AstNodeStmt* build_ast_if_stmt(void) {
    debug("Entry: build_ast_if_stmt");
    consumeToken(); // Consome o 'if'
    verifyTokenAndWalk("(");

    AstNodeStmt* stmt = (AstNodeStmt*) malloc(sizeof(AstNodeStmt));
    stmt->type = STMT_IF;
    stmt->next = NULL;
    stmt->as.if_stmt.then_block = NULL;
    stmt->as.if_stmt.else_block = NULL;

    stmt->as.if_stmt.condition = build_ast_expr();

    verifyTokenAndWalk(")");
    verifyTokenAndWalk("{");

    Token* token = peekToken();
    AstNodeStmt* current_block_stmt = NULL; 
    AstNodeBlock* block = (AstNodeBlock*) malloc(sizeof(AstNodeBlock));
    
    block->stmts = NULL;
    block->stmts_count = 0;
    while (token != NULL && strcmp(token->value, "}") != 0) {
        AstNodeStmt* block_stmt = build_ast_statement();
        if (block_stmt == NULL) break;

        if (current_block_stmt == NULL) {
            current_block_stmt = block_stmt;
        } else {
            current_block_stmt->next = block_stmt;
            current_block_stmt = block_stmt;
        }

        block->stmts_count++;
        block->stmts = (AstNodeStmt**) realloc(block->stmts, sizeof(AstNodeStmt*) * block->stmts_count);
        block->stmts[block->stmts_count - 1] = block_stmt;
        token = peekToken();
    }

    stmt->as.if_stmt.then_block = block;

    verifyTokenAndWalk("}");

    token = peekToken();
    if(strcmp(token->value, "else") == 0) {
        consumeToken();
        stmt->as.if_stmt.else_block = build_ast_else_stmt();
    }
    
    debug("Exit: build_ast_if_stmt");
    return stmt;
}

AstNodeBlock* build_ast_else_stmt(void) {
    debug("Entry: build_ast_else_stmt");
    Token* token = peekToken();

    debug(" 2 else aquiii");
    if (token == NULL) return NULL;

    // consumeToken();

    verifyTokenAndWalk("{");

    AstNodeStmt* current_block_stmt = NULL; 
    AstNodeBlock* block = (AstNodeBlock*) malloc(sizeof(AstNodeBlock));
    
    block->stmts = NULL;
    block->stmts_count = 0;
    while (token != NULL && strcmp(token->value, "}") != 0) {
        AstNodeStmt* block_stmt = build_ast_statement();
        if (block_stmt == NULL) break;

        if (current_block_stmt == NULL) {
            current_block_stmt = block_stmt;
        } else {
            current_block_stmt->next = block_stmt;
            current_block_stmt = block_stmt;
        }

        block->stmts_count++;
        block->stmts = (AstNodeStmt**) realloc(block->stmts, sizeof(AstNodeStmt*) * block->stmts_count);
        block->stmts[block->stmts_count - 1] = block_stmt;
        token = peekToken();
    }

    verifyTokenAndWalk("}");

    debug("Exit: build_ast_else_stmt");

    return block;
}

AstNodeStmt* build_ast_while_stmt(void) {
    debug("Entry: build_ast_while_stmt");
    consumeToken(); // Consome o 'while'
    verifyTokenAndWalk("(");

    AstNodeStmt* stmt = (AstNodeStmt*) malloc(sizeof(AstNodeStmt));
    stmt->type = STMT_WHILE;
    stmt->next = NULL;

    stmt->as.while_stmt.condition = build_ast_expr();

    verifyTokenAndWalk(")");
    verifyTokenAndWalk("{");

    Token* token = peekToken();
    AstNodeStmt* current_block_stmt = NULL; 
    AstNodeBlock* block = (AstNodeBlock*) malloc(sizeof(AstNodeBlock));
    
    block->stmts = NULL;
    block->stmts_count = 0;
    while (token != NULL && strcmp(token->value, "}") != 0) {
        AstNodeStmt* block_stmt = build_ast_statement();
        if (block_stmt == NULL) break;

        if (current_block_stmt == NULL) {
            current_block_stmt = block_stmt;
        } else {
            current_block_stmt->next = block_stmt;
            current_block_stmt = block_stmt;
        }

        block->stmts_count++;
        block->stmts = (AstNodeStmt**) realloc(block->stmts, sizeof(AstNodeStmt*) * block->stmts_count);
        block->stmts[block->stmts_count - 1] = block_stmt;
        token = peekToken();
    }

    stmt->as.while_stmt.body = block;

    verifyTokenAndWalk("}");

    debug("Exit: build_ast_while_stmt");

    return stmt;
}

AstNodeStmt* build_ast_define_function_stmt(void) {
    Token* token = consumeToken();

    if(token == NULL || strcmp(token->value, "function") != 0) {
        throwError(
            ERROR_EXPECTED_KEYWORD, 
            token->line,
            ERRORS_TEXT[ERROR_EXPECTED_KEYWORD], 
            "function"
        );
    }

    token = peekToken();
    if(token == NULL || token->type != IDENTIFIER) {
        throwError(
            ERROR_EXPECTED_FUNCTION_NAME, 
            token->line,
            ERRORS_TEXT[ERROR_EXPECTED_FUNCTION_NAME]
        );
    }

    AstNodeStmt* stmt = (AstNodeStmt*) malloc(sizeof(AstNodeStmt));
    stmt->type = STMT_FUNCTION_DEF;
    stmt->next = NULL;

    AstNodeDefinitionFunction* def_function_stmt = (AstNodeDefinitionFunction*) malloc(sizeof(AstNodeDefinitionFunction));
    def_function_stmt->name = strdup(token->value);
    def_function_stmt->params_count = 0;
    def_function_stmt->params = NULL;

    consumeToken();
    verifyTokenAndWalk("(");
    token = peekToken();

    AstNodeParamFunction* current_param = (AstNodeParamFunction*) malloc(sizeof(AstNodeParamFunction));

    char* valid_tokens[] = {",", ")"};
    while(strcmp(token->value, ")") != 0) {
        AstNodeParamFunction* param = build_ast_param_function();

        if(param == NULL) {
            consumeToken();
            verifyTokenAndWalk(")");
            break;
        }

        if(current_param == NULL) {
            current_param = param;
        } else {
            current_param->next = param;
            current_param = param;
        }

        def_function_stmt->params_count++;
        def_function_stmt->params = (AstNodeParamFunction**) realloc(
            def_function_stmt->params, 
            sizeof(AstNodeParamFunction*) * def_function_stmt->params_count
        );
        def_function_stmt->params[def_function_stmt->params_count - 1] = param;
        
        consumeToken();
        token = peekToken();

        if(!inStringArray(valid_tokens, ARRAY_SIZE(valid_tokens), token->value)) {
            throwError(
                ERROR_MISSING_TOKEN, 
                token->line,
                ERRORS_TEXT[ERROR_MISSING_TOKEN], 
                "')' or ','"
            );
        }
    }

    consumeToken();
    verifyTokenAndWalk(":");

    token = peekToken();

    if(token == NULL || token->type != TYPE) {
        throwError(
            ERROR_EXPECTED_RETURN_TYPE, 
            token->line,
            ERRORS_TEXT[ERROR_EXPECTED_RETURN_TYPE]
        );
    }

    if(strcmp(token->value, "void") == 0) {
        def_function_stmt->return_type = TYPE_VOID;
    } else if(strcmp(token->value, "number") == 0) {
        def_function_stmt->return_type = TYPE_NUMBER;
    } else if(strcmp(token->value, "bool") == 0) {
        def_function_stmt->return_type = TYPE_BOOL;
    } else if(strcmp(token->value, "string") == 0) {
        def_function_stmt->return_type = TYPE_STRING;
    } else {
        throwError(
            ERROR_INVALID_TYPE, 
            token->line,
            ERRORS_TEXT[ERROR_INVALID_TYPE], 
            "Invalid return type.", 
            "'void', 'number', 'bool', or 'string'"
        );
    }

    consumeToken();
    verifyTokenAndWalk("{");
    token = peekToken();


    AstNodeStmt* current_block_stmt = NULL; 
    AstNodeBlock* block = (AstNodeBlock*) malloc(sizeof(AstNodeBlock));
    
    block->stmts = NULL;
    block->stmts_count = 0;
    while (token != NULL && strcmp(token->value, "}") != 0) {

        AstNodeStmt* block_stmt = build_ast_statement();
        if (block_stmt == NULL) break;

        if (current_block_stmt == NULL) {
            current_block_stmt = block_stmt;
        } else {
            current_block_stmt->next = block_stmt;
            current_block_stmt = block_stmt;
        }

        block->stmts_count++;
        block->stmts = (AstNodeStmt**) realloc(block->stmts, sizeof(AstNodeStmt*) * block->stmts_count);
        block->stmts[block->stmts_count - 1] = block_stmt;

        token = peekToken();

        if(block_stmt->type == STMT_RETURN) break;
    }

    def_function_stmt->block = block;
    stmt->as.def_function_stmt = *def_function_stmt;

    verifyTokenAndWalk("}");
    
    return stmt;
}

AstNodeStmt* build_ast_return(void) {
    debug("Entry: build_ast_return");

    consumeNode();
    Node* node = peekNode();
    Token* token = node->value;

    debug(" build_ast_return token: %s ", token->value);

    AstNodeStmt* stmt = (AstNodeStmt*) malloc(sizeof(AstNodeStmt));
    stmt->type = STMT_RETURN;
    AstNodeReturn* return_stmt = (AstNodeReturn*) malloc(sizeof(AstNodeReturn));
    return_stmt->return_type = RETURN_TYPE_VOID;

    if(strcmp(token->value, ";") == 0) {
        debug("Exit: build_ast_return NULL");
        consumeToken();
        stmt->as.return_stmt = *return_stmt;
        return stmt;
    }

    debug(" build_ast_return node: %s ", node->value->value);
        
    if (node == NULL) throwError(
        ERROR_EXPECTED_VALID_RETURN, 
        token->line,
        ERRORS_TEXT[ERROR_EXPECTED_VALID_RETURN]
    );
    if (node->prev == NULL) throwError(
        ERROR_EXPECTED_VALID_RETURN, 
        token->line,
        ERRORS_TEXT[ERROR_EXPECTED_VALID_RETURN]
    );
    if (node->prev->value == NULL) throwError(
        ERROR_EXPECTED_VALID_RETURN, 
        token->line,
        ERRORS_TEXT[ERROR_EXPECTED_VALID_RETURN]
    );

    if(token->type == IDENTIFIER && strcmp(node->prev->value->value, "(") == 0) {
        AstNodeStmt* call_func_stmt = build_ast_call_function_stmt();
        if(stmt == NULL) throwError(
            ERROR_EXPECTED_VALID_RETURN, 
            token->line,
            ERRORS_TEXT[ERROR_EXPECTED_VALID_RETURN]
        );
        return_stmt->as.call = call_func_stmt->as.call_function_stmt;
        return_stmt->return_type = RETURN_TYPE_CALL;
        free(call_func_stmt);
        stmt->as.return_stmt = *return_stmt;
    } else if(
        token->type == LITERAL
        || token->type == IDENTIFIER
        || node->prev->value->type == OPERATOR
    ) {
        AstNodeExpr* expr = build_ast_expr();
        if(expr == NULL) throwError(
            ERROR_EXPECTED_VALID_RETURN, 
            token->line,
            ERRORS_TEXT[ERROR_EXPECTED_VALID_RETURN]
        );
        return_stmt->return_type = RETURN_TYPE_EXPR;
        
        return_stmt->as.expr = *expr;
        free(expr);
        stmt->as.return_stmt = *return_stmt;
    }

    free(return_stmt);
    Token* t = peekToken();
    debug("Exit: build_ast_return -> %s", t->value); 
    if(strcmp(t->value, ")") == 0) consumeToken();
    verifySemiColon();
    return stmt;
}

AstNodeStmt* build_ast_call_function_stmt(void) {
    debug("Entry: build_ast_call_function_stmt");
    Node* node = peekNode();
    if (node == NULL) return NULL;
    if (node->prev == NULL) return NULL;

    if(node->prev->value->type == OPERATOR) {
        return build_ast_assignment();
    }

    consumeNode();
    char* func_name = node->value->value;

    verifyTokenAndWalk("(");

    AstNodeStmt* stmt = (AstNodeStmt*) malloc(sizeof(AstNodeStmt));
    stmt->type = STMT_FUNCTION_CALL;
    stmt->next = NULL;

    stmt->as.call_function_stmt.name = strdup(func_name);
    stmt->as.call_function_stmt.args_count = 0;
    stmt->as.call_function_stmt.args = NULL;

    AstNodeArgFunction* current_arg = (AstNodeArgFunction*) malloc(sizeof(AstNodeArgFunction));

    Token* token = peekToken();
    debug(" first arg: %s", token->value);
    char* valid_tokens[] = {",", ")"};
    while(strcmp(token->value, ")") != 0) {
        AstNodeArgFunction* arg = build_ast_arg_function();

        if(current_arg == NULL) {
            current_arg = arg;
        } else {
            current_arg->next = arg;
            current_arg = arg;
        }

        stmt->as.call_function_stmt.args_count++;
        stmt->as.call_function_stmt.args = (AstNodeArgFunction**) realloc(
            stmt->as.call_function_stmt.args, 
            sizeof(AstNodeArgFunction*) * stmt->as.call_function_stmt.args_count
        );
        stmt->as.call_function_stmt.args[stmt->as.call_function_stmt.args_count - 1] = arg;
        token = consumeToken();

        if(!inStringArray(valid_tokens, ARRAY_SIZE(valid_tokens), token->value)) {
            throwError(
                ERROR_MISSING_TOKEN, 
                token->line,
                ERRORS_TEXT[ERROR_MISSING_TOKEN], 
                "')' or ','"
            );
        }
    }

    return stmt;

}

AstNodeArgFunction* build_ast_arg_function(void) {
    debug("Entry: build_ast_arg_function");
    Token* token = peekToken();
    if(token == NULL) return NULL;

    AstNodeArgFunction* arg = (AstNodeArgFunction*) malloc(sizeof(AstNodeArgFunction));
    arg->next = NULL;
    arg->expr = build_ast_expr();

    debug("Exit: build_ast_arg_function");
    return arg;
}

AstNodeParamFunction* build_ast_param_function(void) {
    debug("Entry: build_ast_param_function");
    Token* token = peekToken();
    if(token == NULL) return NULL;

    if(token->type != TYPE) {
        throwError(
            ERROR_EXPECTED_PARAM_TYPE, 
            token->line,    
            ERRORS_TEXT[ERROR_EXPECTED_PARAM_TYPE]
        );
    }

    AstNodeParamFunction* param = (AstNodeParamFunction*) malloc(sizeof(AstNodeParamFunction));
    if(strcmp(token->value, "string") == 0) {
        param->var_type = TYPE_STRING;
    } else if(strcmp(token->value, "number") == 0) {
        param->var_type = TYPE_NUMBER;
    } else if(strcmp(token->value, "bool") == 0) {
        param->var_type = TYPE_BOOL;
    } else {
        throwError(
            ERROR_INVALID_TYPE, 
            token->line,
            ERRORS_TEXT[ERROR_INVALID_TYPE], 
            "Invalid type for function parameter.", 
            "'number', 'bool', or 'string'"
        );
    }

    consumeToken(); 
    token = peekToken();

    if(token == NULL || token->type != IDENTIFIER) {
        throwError(
            ERROR_EXPECTED_PARAM_NAME,
            token->line, 
            ERRORS_TEXT[ERROR_EXPECTED_PARAM_NAME]
        );
    }

    param->var_name = strdup(token->value);

    debug("Exit: build_ast_param_function");
    return param;
}

AstNodeStmt* build_ast_assignment(void) {
    debug("Entry: build_ast_assignment");
    Token* token = peekToken();
    if (token == NULL) return NULL;
    
    AstNodeStmt* stmt = (AstNodeStmt*) malloc(sizeof(AstNodeStmt));
    stmt->type = STMT_ASSIGNMENT;
    stmt->next = NULL;

    // 1. Processa o TIPO da variável (opcional em reatribuições)
    if (token->type == TYPE) {
        if(strcmp(token->value, "void") == 0) {
            throwError(
                ERROR_INVALID_TYPE, 
                token->line,
                ERRORS_TEXT[ERROR_INVALID_TYPE], 
                "Type 'void' in variables is not permitted.", ""
            );
        }
        stmt->as.assignment.var_type = strdup(token->value);
        consumeToken();
        token = peekToken();
    } else {
        stmt->as.assignment.var_type = NULL; // Permite reatribuição (ex: x = 10)
    }

    // 2. Processa o NOME da variável
    if (token != NULL && token->type == IDENTIFIER) {
        stmt->as.assignment.var_name = strdup(token->value);
        consumeToken();
        token = peekToken();
    } else {
        throwError(
            ERROR_EXPECTED_VAR_NAME, 
            token->line,
            ERRORS_TEXT[ERROR_EXPECTED_VAR_NAME]
        );
    }

    // 3. Processa o OPERADOR de atribuição (ex: "=", "+=")
    if (token != NULL && token->type == OPERATOR) {
        stmt->as.assignment.op = strdup(token->value);
        consumeToken();
    } else {
        throwError(
            ERROR_EXPECTED_OPERATOR, 
            token->line,
            ERRORS_TEXT[ERROR_EXPECTED_OPERATOR], 
            "", 
            "'=', '+=', '-=', '*=', '/=' or '^='"
        );
    }

    // 4. Processa a EXPRESSÃO completa
    stmt->as.assignment.value = build_ast_expr();

    debug("Exit: build_ast_assignment");
    return stmt;
}

AstNodeExpr* build_ast_primary(void) {
    debug("Entry: build_ast_primary");
    Token* token = peekToken();

    if (token == NULL) return NULL;


    if (token->type == LITERAL) {
        debug("Exit: 1 build_ast_primary");
        return build_ast_literal();
    } 
    else if (token->type == IDENTIFIER) {
        debug("Exit: 2 build_ast_primary");
        return build_ast_variable();
    }

    debug("Exit: 3 build_ast_primary");
    return NULL;
}

AstNodeExpr* build_ast_literal(void) {
    debug("Entry: build_ast_literal");
    Token* token = peekToken();
    if (token == NULL) return NULL;

    AstNodeExpr* expr = (AstNodeExpr*) malloc(sizeof(AstNodeExpr));
    expr->type = EXPR_LITERAL;
    expr->as.literal.value = strdup(token->value);

    if (startsWith(token->value, "\"") && endsWith(token->value, "\"")) {
        expr->as.literal.type = TYPE_STRING;
    } else if (isNumber(token->value) != 0) {
        expr->as.literal.type = TYPE_NUMBER;
    } else if (strcmp(token->value, "true") == 0 || strcmp(token->value, "false") == 0) {
        expr->as.literal.type = TYPE_BOOL;
    }

    consumeToken();
    debug("Exit: build_ast_literal");
    return expr;
}

AstNodeExpr* build_ast_variable(void) {
    debug("Entry: build_ast_variable");
    Token* token = peekToken();
    if (token == NULL) return NULL;

    AstNodeExpr* expr = (AstNodeExpr*) malloc(sizeof(AstNodeExpr));
    expr->type = EXPR_VARIABLE;
    expr->as.variable.name = strdup(token->value);

    consumeToken();
    debug("Exit: build_ast_variable");
    return expr;
}

AstNodeExpr* build_ast_expr(void) {
    debug("Entry: build_ast_expr");
    AstNodeExpr* left = build_ast_primary();
    if (left == NULL) return NULL;

    Token* next_token = peekToken();

    if (next_token != NULL && next_token->type == OPERATOR) {
        Token* op_token = consumeToken();

        AstNodeExpr* binary_expr = (AstNodeExpr*) malloc(sizeof(AstNodeExpr));
        binary_expr->type = EXPR_BINARY;
        binary_expr->as.binary.left = left;
        binary_expr->as.binary.op = strdup(op_token->value);
        binary_expr->as.binary.right = build_ast_expr();

        return binary_expr;
    }

    debug("Exit: build_ast_expr");
    return left;
}