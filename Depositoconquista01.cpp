/*
 * =====================================================================
 * CONTROLE DE ESTOQUE - DEPÓSITO CONQUISTA (PROJETO NOVATECH)
 * Versão 2.9 - Com Opção de Alterar/Editar Dados do Produto
 * =====================================================================
 */

#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <iomanip>
#include <algorithm>
#include <cctype>

using namespace std;

// Estrutura que representa um produto no Depósito Conquista
struct Produto {
    string codigo;
    string descricao;
    string unidade;
    long long saldo;
    long long estoqueMinimo;
    double precoCusto;
    string validade; // Formato DD/MM/AAAA ou "N/A"
};

// Estrutura para o Histórico de Movimentações (Entrada / Saída)
struct Movimentacao {
    string data;      // Formato DD/MM/AAAA
    string codigoProd;
    string tipo;      // "ENTRADA" ou "SAIDA"
    long long quantidade;
};

// Nomes dos arquivos de persistência local
const string NOME_ARQUIVO = "estoque_conquista.txt";
const string NOME_ARQUIVO_MOV = "movimentacoes_conquista.txt";

// Declaração de funções
void carregarArquivo(vector<Produto>& produtos);
void salvarArquivo(const vector<Produto>& produtos);
void carregarMovimentacoes(vector<Movimentacao>& movimentacoes);
void salvarMovimentacao(const Movimentacao& m);

void cadastrarProduto(vector<Produto>& produtos);
void consultarProduto(const vector<Produto>& produtos);
void listarProdutos(const vector<Produto>& produtos);
void alterarProduto(vector<Produto>& produtos); // <-- NOVA FUNÇÃO DE EDIÇÃO
void registrarMovimentacao(vector<Produto>& produtos, vector<Movimentacao>& movimentacoes, bool tipoEntrada);
void relatorioEstoqueBaixo(const vector<Produto>& produtos);
void relatorioMovimentacoesPeriodo(const vector<Movimentacao>& movimentacoes);
void pesquisarPorValidade(const vector<Produto>& produtos);

void menuCadastro(vector<Produto>& produtos);
void menuMovimentacao(vector<Produto>& produtos, vector<Movimentacao>& movimentacoes);
void menuConsultas(const vector<Produto>& produtos, const vector<Movimentacao>& movimentacoes);
void pausar();

int main() {
    vector<Produto> produtos;
    vector<Movimentacao> movimentacoes;
    
    carregarArquivo(produtos);
    carregarMovimentacoes(movimentacoes);

    long long opcao;
    do {
        cout << "\n==================================================\n";
        cout << "   DEPOSITO CONQUISTA - CONTROLE DE ESTOQUE (V2.9)\n";
        cout << "==================================================\n";
        cout << "1. Cadastro de Produtos\n";
        cout << "2. Movimentacao de Estoque (com Data)\n";
        cout << "3. Consultas e Relatorios\n";
        cout << "0. Sair e Salvar\n";
        cout << "--------------------------------------------------\n";
        cout << "Escolha uma opcao: ";
        cin >> opcao;

        if (cin.fail()) {
            cin.clear();
            cin.ignore(10000, '\n');
            cout << "\nOpcao invalida! Informe um numero.\n";
            continue;
        }

        switch (opcao) {
            case 1:
                menuCadastro(produtos);
                break;
            case 2:
                menuMovimentacao(produtos, movimentacoes);
                break;
            case 3:
                menuConsultas(produtos, movimentacoes);
                break;
            case 0:
                salvarArquivo(produtos);
                cout << "\nDados salvos com sucesso. Encerrando o sistema...\n";
                break;
            default:
                cout << "\nOpcao invalida! Tente novamente.\n";
        }
    } while (opcao != 0);

    return 0;
}

// Carrega produtos do arquivo TXT/CSV
void carregarArquivo(vector<Produto>& produtos) {
    ifstream arquivo(NOME_ARQUIVO);
    if (!arquivo.is_open()) {
        salvarArquivo(produtos);
        return; 
    }

    string linha;
    while (getline(arquivo, linha)) {
        if (linha.empty()) continue;
        stringstream ss(linha);
        string segmento;
        Produto p;

        getline(ss, p.codigo, ';');
        getline(ss, p.descricao, ';');
        getline(ss, p.unidade, ';');
        
        getline(ss, segmento, ';'); p.saldo = stoll(segmento);
        getline(ss, segmento, ';'); p.estoqueMinimo = stoll(segmento);
        getline(ss, segmento, ';'); p.precoCusto = stod(segmento);
        
        getline(ss, p.validade, ';');

        produtos.push_back(p);
    }
    arquivo.close();
}

// Salva produtos no arquivo local
void salvarArquivo(const vector<Produto>& produtos) {
    ofstream arquivo(NOME_ARQUIVO);
    for (const auto& p : produtos) {
        arquivo << p.codigo << ";"
                << p.descricao << ";"
                << p.unidade << ";"
                << p.saldo << ";"
                << p.estoqueMinimo << ";"
                << fixed << setprecision(2) << p.precoCusto << ";"
                << p.validade << "\n";
    }
    arquivo.close();
}

// Carrega o histórico de movimentações
void carregarMovimentacoes(vector<Movimentacao>& movimentacoes) {
    ifstream arquivo(NOME_ARQUIVO_MOV);
    if (!arquivo.is_open()) return;

    string linha;
    while (getline(arquivo, linha)) {
        if (linha.empty()) continue;
        stringstream ss(linha);
        string segmento;
        Movimentacao m;

        getline(ss, m.data, ';');
        getline(ss, m.codigoProd, ';');
        getline(ss, m.tipo, ';');
        getline(ss, segmento, ';'); m.quantidade = stoll(segmento);

        movimentacoes.push_back(m);
    }
    arquivo.close();
}

// Salva uma nova movimentação no arquivo de histórico
void salvarMovimentacao(const Movimentacao& m) {
    ofstream arquivo(NOME_ARQUIVO_MOV, ios::app);
    arquivo << m.data << ";"
            << m.codigoProd << ";"
            << m.tipo << ";"
            << m.quantidade << "\n";
    arquivo.close();
}

// Busca índice do produto por código exato
int buscarIndiceProduto(const vector<Produto>& produtos, const string& codigo) {
    for (size_t i = 0; i < produtos.size(); i++) {
        if (produtos[i].codigo == codigo) {
            return (int)i;
        }
    }
    return -1;
}

// Cadastrar novo produto
void cadastrarProduto(vector<Produto>& produtos) {
    Produto p;
    cout << "\n--- CADASTRO DE NOVO PRODUTO ---\n";
    cout << "Codigo do produto: ";
    cin >> ws;
    getline(cin, p.codigo);

    if (buscarIndiceProduto(produtos, p.codigo) != -1) {
        cout << "\nERRO: Ja existe um produto cadastrado com esse codigo!\n";
        return;
    }

    cout << "Descricao (ex: Curva PVC 90 25mm): ";
    getline(cin, p.descricao);
    
    cout << "Unidade de medida (UN, CX, M, KG): ";
    cin >> p.unidade;

    cout << "Saldo inicial em estoque: ";
    cin >> p.saldo;
    
    cout << "Estoque minimo (alerta de reposicao): ";
    cin >> p.estoqueMinimo;

    if (p.saldo < 0 || p.estoqueMinimo < 0) {
        cout << "\nERRO: Saldo e estoque minimo nao podem ser negativos.\n";
        return;
    }

    cout << "Preco de custo (R$): ";
    cin >> p.precoCusto;

    cin.ignore(10000, '\n');

    string temValidade;
    cout << "O produto possui validade? (S - Sim / N - Nao): ";
    getline(cin, temValidade);

    if (!temValidade.empty() && (toupper(temValidade[0]) == 'S')) {
        cout << "Digite a data de validade (DD/MM/AAAA): ";
        getline(cin, p.validade);
        if (p.validade.empty()) {
            p.validade = "N/A";
        }
    } else {
        p.validade = "N/A";
    }

    produtos.push_back(p);
    salvarArquivo(produtos);
    cout << "\nProduto cadastrado com sucesso!\n";
}

// Alterar / Editar Produto Cadastrado
void alterarProduto(vector<Produto>& produtos) {
    if (produtos.empty()) {
        cout << "\nNenhum produto cadastrado para alterar.\n";
        return;
    }

    string codigo;
    cout << "\n--- ALTERAR / EDITAR PRODUTO ---\n";
    cout << "Digite o codigo do produto que deseja alterar: ";
    cin >> ws;
    getline(cin, codigo);

    int idx = buscarIndiceProduto(produtos, codigo);
    if (idx == -1) {
        cout << "\nProduto com o codigo '" << codigo << "' nao foi encontrado.\n";
        return;
    }

    Produto& p = produtos[idx];
    cout << "\nProduto encontrado: [" << p.codigo << "] " << p.descricao << "\n";
    cout << "O que voce deseja alterar?\n";
    cout << "1. Nome (Descricao)\n";
    cout << "2. Unidade de Medida\n";
    cout << "3. Saldo em Estoque\n";
    cout << "4. Estoque Minimo\n";
    cout << "5. Preco de Custo\n";
    cout << "6. Validade\n";
    cout << "0. Cancelar\n";
    cout << "Escolha uma opcao: ";
    
    int opAlt;
    cin >> opAlt;

    if (cin.fail()) {
        cin.clear();
        cin.ignore(10000, '\n');
        cout << "\nOpcao invalida.\n";
        return;
    }

    cin.ignore(10000, '\n'); // Limpa buffer

    switch (opAlt) {
        case 1:
            cout << "Descricao atual: " << p.descricao << "\n";
            cout << "Nova descricao: ";
            getline(cin, p.descricao);
            break;
        case 2:
            cout << "Unidade atual: " << p.unidade << "\n";
            cout << "Nova unidade: ";
            cin >> p.unidade;
            break;
        case 3:
            cout << "Saldo atual: " << p.saldo << "\n";
            cout << "Novo saldo: ";
            cin >> p.saldo;
            break;
        case 4:
            cout << "Estoque minimo atual: " << p.estoqueMinimo << "\n";
            cout << "Novo estoque minimo: ";
            cin >> p.estoqueMinimo;
            break;
        case 5:
            cout << "Preco de custo atual: R$ " << fixed << setprecision(2) << p.precoCusto << "\n";
            cout << "Novo preco de custo: R$ ";
            cin >> p.precoCusto;
            break;
        case 6:
            cout << "Validade atual: " << p.validade << "\n";
            cout << "Nova validade (DD/MM/AAAA ou N/A): ";
            getline(cin, p.validade);
            break;
        case 0:
            cout << "Operacao cancelada.\n";
            return;
        default:
            cout << "Opcao invalida.\n";
            return;
    }

    salvarArquivo(produtos);
    cout << "\nProduto alterado com sucesso!\n";
}

// Consultar produto por código ou descrição parcial
void consultarProduto(const vector<Produto>& produtos) {
    if (produtos.empty()) {
        cout << "\nNenhum produto cadastrado no sistema.\n";
        return;
    }

    string termo;
    cout << "\n--- CONSULTAR PRODUTO ---\n";
    cout << "Digite parte da descricao ou codigo para buscar: ";
    cin >> ws;
    getline(cin, termo);

    bool encontrado = false;
    cout << "\n------------------------------------------------------------------------\n";
    cout << left << setw(10) << "CODIGO" << setw(25) << "DESCRICAO" << setw(8) << "UN" << setw(10) << "SALDO" << setw(10) << "MIN" << setw(12) << "CUSTO (R$)" << setw(10) << "VALIDADE" << endl;
    cout << "------------------------------------------------------------------------\n";

    for (const auto& p : produtos) {
        string descLower = p.descricao;
        string termoLower = termo;
        transform(descLower.begin(), descLower.end(), descLower.begin(), ::tolower);
        transform(termoLower.begin(), termoLower.end(), termoLower.begin(), ::tolower);

        if (p.codigo.find(termo) != string::npos || descLower.find(termoLower) != string::npos) {
            cout << left << setw(10) << p.codigo
                 << setw(25) << p.descricao.substr(0, 24)
                 << setw(8) << p.unidade
                 << setw(10) << p.saldo
                 << setw(10) << p.estoqueMinimo
                 << "R$ " << setw(9) << fixed << setprecision(2) << p.precoCusto
                 << setw(10) << p.validade << endl;
            encontrado = true;
        }
    }
    cout << "------------------------------------------------------------------------\n";

    if (!encontrado) {
        cout << "Nenhum produto encontrado com o termo informado.\n";
    }
}

// Listar todos os produtos
void listarProdutos(const vector<Produto>& produtos) {
    cout << "\n--- LISTA DE TODOS OS PRODUTOS ---\n";
    if (produtos.empty()) {
        cout << "Nenhum produto cadastrado.\n";
        return;
    }

    cout << "------------------------------------------------------------------------\n";
    cout << left << setw(10) << "CODIGO" << setw(25) << "DESCRICAO" << setw(8) << "UN" << setw(10) << "SALDO" << setw(10) << "MIN" << setw(12) << "CUSTO (R$)" << setw(10) << "VALIDADE" << endl;
    cout << "------------------------------------------------------------------------\n";

    for (const auto& p : produtos) {
        cout << left << setw(10) << p.codigo
             << setw(25) << p.descricao.substr(0, 24)
             << setw(8) << p.unidade
             << setw(10) << p.saldo
             << setw(10) << p.estoqueMinimo
             << "R$ " << setw(9) << fixed << setprecision(2) << p.precoCusto
             << setw(10) << p.validade << endl;
             
        if (p.saldo <= p.estoqueMinimo) {
            cout << "  -> [ALERTA] Estoque baixo ou zerado! (Minimo: " << p.estoqueMinimo << ")\n";
        }
        if (p.validade != "N/A" && p.validade != "N") {
            cout << "  -> [INFO Validade] Verificar lote do produto " << p.descricao << " com vencimento em: " << p.validade << "\n";
        }
    }
    cout << "------------------------------------------------------------------------\n";
}

// Registrar Entrada ou Saída com Busca por Código ou Nome
void registrarMovimentacao(vector<Produto>& produtos, vector<Movimentacao>& movimentacoes, bool tipoEntrada) {
    if (produtos.empty()) {
        cout << "\nCadastre produtos antes de registrar movimentacoes.\n";
        return;
    }

    string termoBusca;
    cout << (tipoEntrada ? "\n--- REGISTRAR ENTRADA DE ESTOQUE ---\n" : "\n--- REGISTRAR SAIDA (VENDA) ---\n");
    cout << "Digite o codigo ou parte da descricao do produto: ";
    cin >> ws;
    getline(cin, termoBusca);

    int idx = buscarIndiceProduto(produtos, termoBusca);

    if (idx == -1) {
        vector<int> encontrados;
        for (size_t i = 0; i < produtos.size(); i++) {
            string descLower = produtos[i].descricao;
            string termoLower = termoBusca;
            transform(descLower.begin(), descLower.end(), descLower.begin(), ::tolower);
            transform(termoLower.begin(), termoLower.end(), termoLower.begin(), ::tolower);

            if (descLower.find(termoLower) != string::npos) {
                encontrados.push_back((int)i);
            }
        }

        if (encontrados.empty()) {
            cout << "Nenhum produto encontrado com o termo '" << termoBusca << "'.\n";
            return;
        } else if (encontrados.size() == 1) {
            idx = encontrados[0];
        } else {
            cout << "\nForam encontrados varios produtos com esse termo. Escolha o codigo correto:\n";
            cout << "------------------------------------------------------------------\n";
            cout << left << setw(10) << "CODIGO" << setw(35) << "DESCRICAO" << setw(10) << "SALDO" << endl;
            cout << "------------------------------------------------------------------\n";
            for (int i : encontrados) {
                cout << left << setw(10) << produtos[i].codigo
                     << setw(35) << produtos[i].descricao.substr(0, 34)
                     << setw(10) << produtos[i].saldo << endl;
            }
            cout << "------------------------------------------------------------------\n";
            cout << "Digite o CODIGO exato do produto desejado: ";
            string codExato;
            cin >> ws;
            getline(cin, codExato);
            idx = buscarIndiceProduto(produtos, codExato);
            if (idx == -1) {
                cout << "Codigo invalido.\n";
                return;
            }
        }
    }

    Produto& p = produtos[idx];
    Movimentacao m;
    m.codigoProd = p.codigo;
    m.tipo = tipoEntrada ? "ENTRADA" : "SAIDA";

    cout << "\nProduto selecionado: [" << p.codigo << "] " << p.descricao << " (Saldo atual: " << p.saldo << " " << p.unidade << ")\n";
    
    cout << "Data da movimentacao (DD/MM/AAAA): ";
    cin >> ws;
    getline(cin, m.data);
    if (m.data.empty()) {
        m.data = "N/A";
    }

    cout << "Informe a quantidade a " << (tipoEntrada ? "adicionar: " : "dar baixa (vender): ");
    cin >> m.quantidade;

    if (m.quantidade <= 0) {
        cout << "\nA quantidade deve ser maior que zero.\n";
        return;
    }

    if (!tipoEntrada && m.quantidade > p.saldo) {
        cout << "\nERRO: Saldo insuficiente em estoque! Saldo disponivel: " << p.saldo << "\n";
        return;
    }

    if (tipoEntrada) {
        p.saldo += m.quantidade;
        cout << "Deseja atualizar o preco de custo atual? (1-Sim / 2-Nao): ";
        int opCusto;
        cin >> opCusto;
        if (opCusto == 1) {
            cout << "Novo preco de custo (R$): ";
            cin >> p.precoCusto;
        }
    } else {
        p.saldo -= m.quantidade;
    }

    salvarArquivo(produtos);
    salvarMovimentacao(m);
    movimentacoes.push_back(m);

    cout << "\nMovimentacao registrada com sucesso! Novo saldo: " << p.saldo << "\n";

    if (p.saldo <= p.estoqueMinimo) {
        cout << "ALERTA: O produto esta com saldo abaixo ou igual ao estoque minimo (" << p.estoqueMinimo << ")!\n";
    }
}

// Relatório 2: Estoque Baixo
void relatorioEstoqueBaixo(const vector<Produto>& produtos) {
    cout << "\n--- RELATORIO DE PRODUTOS ABAIXO DO ESTOQUE MINIMO ---\n";
    bool alertaEncontrado = false;

    cout << "------------------------------------------------------------------\n";
    cout << left << setw(10) << "CODIGO" << setw(30) << "DESCRICAO" << setw(10) << "SALDO" << setw(10) << "MINIMO" << endl;
    cout << "------------------------------------------------------------------\n";

    for (const auto& p : produtos) {
        if (p.saldo <= p.estoqueMinimo) {
            cout << left << setw(10) << p.codigo
                 << setw(30) << p.descricao.substr(0, 29)
                 << setw(10) << p.saldo
                 << setw(10) << p.estoqueMinimo << endl;
            alertaEncontrado = true;
        }
    }
    cout << "------------------------------------------------------------------\n";

    if (!alertaEncontrado) {
        cout << "Otimo! Nao ha produtos abaixo do estoque minimo no momento.\n";
    }
}

// Relatório 3: Consultar Movimentações de um Período
void relatorioMovimentacoesPeriodo(const vector<Movimentacao>& movimentacoes) {
    cout << "\n--- RELATORIO DE MOVIMENTACOES POR PERIODO ---\n";
    if (movimentacoes.empty()) {
        cout << "Nenhuma movimentacao registrada no sistema.\n";
        return;
    }

    string dataBusca;
    cout << "Digite a data ou mes/ano para filtrar (ex: 20/11/2026): ";
    cin >> ws;
    getline(cin, dataBusca);

    bool encontrado = false;
    cout << "\n------------------------------------------------------------------\n";
    cout << left << setw(12) << "DATA" << setw(12) << "CODIGO" << setw(12) << "TIPO" << setw(12) << "QTD" << endl;
    cout << "------------------------------------------------------------------\n";

    for (const auto& m : movimentacoes) {
        if (m.data.find(dataBusca) != string::npos) {
            cout << left << setw(12) << m.data
                 << setw(12) << m.codigoProd
                 << setw(12) << m.tipo
                 << setw(12) << m.quantidade << endl;
            encontrado = true;
        }
    }
    cout << "------------------------------------------------------------------\n";

    if (!encontrado) {
        cout << "Nenhuma movimentacao encontrada para o filtro informado.\n";
    }
}

// Relatório 4: Pesquisar Produtos pela Validade
void pesquisarPorValidade(const vector<Produto>& produtos) {
    cout << "\n--- PESQUISA DE PRODUTOS POR VALIDADE E ALERTA DE VENCIMENTO ---\n";
    if (produtos.empty()) {
        cout << "Nenhum produto cadastrado.\n";
        return;
    }

    string termoValidade;
    cout << "Digite a validade desejada ou mes/ano (ex: 12/2026): ";
    cin >> ws;
    getline(cin, termoValidade);

    bool encontrado = false;
    cout << "\n------------------------------------------------------------------------\n";
    cout << left << setw(10) << "CODIGO" << setw(25) << "DESCRICAO" << setw(8) << "UN" << setw(10) << "SALDO" << setw(12) << "VALIDADE" << endl;
    cout << "------------------------------------------------------------------------\n";

    for (const auto& p : produtos) {
        if (p.validade.find(termoValidade) != string::npos) {
            cout << left << setw(10) << p.codigo
                 << setw(25) << p.descricao.substr(0, 24)
                 << setw(8) << p.unidade
                 << setw(10) << p.saldo
                 << setw(12) << p.validade << endl;
                 
            cout << "  -> [ATENCAO] Produto com vencimento proximo ou programado para: " << p.validade << " (Fique atento ao prazo de 1 mes para baixa/reposicao).\n";
            encontrado = true;
        }
    }
    cout << "------------------------------------------------------------------------\n";

    if (!encontrado) {
        cout << "Nenhum produto encontrado com essa validade.\n";
    }
}

void pausar() {
    cout << "\nPressione ENTER para continuar...";
    cin.ignore(10000, '\n');
    cin.get();
}

void menuCadastro(vector<Produto>& produtos) {
    long long op;
    do {
        cout << "\n==================================================\n";
        cout << "               CADASTRO DE PRODUTOS               \n";
        cout << "==================================================\n";
        cout << "1. Cadastrar Novo Produto\n";
        cout << "2. Consultar Produto\n";
        cout << "3. Listar Todos os Produtos\n";
        cout << "4. Alterar / Editar Produto\n"; // <-- OPÇÃO ADICIONADA AO MENU
        cout << "0. Voltar ao Menu Principal\n";
        cout << "--------------------------------------------------\n";
        cout << "Escolha uma opcao: ";
        cin >> op;

        if (cin.fail()) {
            cin.clear();
            cin.ignore(10000, '\n');
            continue;
        }

        switch (op) {
            case 1: cadastrarProduto(produtos); break;
            case 2: consultarProduto(produtos); break;
            case 3: listarProdutos(produtos); break;
            case 4: alterarProduto(produtos); break; // <-- CHAMADA DA FUNÇÃO
            case 0: break;
            default: cout << "\nOpcao invalida.\n";
        }
        if (op != 0) pausar();
    } while (op != 0);
}

void menuMovimentacao(vector<Produto>& produtos, vector<Movimentacao>& movimentacoes) {
    long long op;
    do {
        cout << "\n==================================================\n";
        cout << "             MOVIMENTACAO DE ESTOQUE              \n";
        cout << "==================================================\n";
        cout << "1. Registrar Entrada (Compra com Data)\n";
        cout << "2. Registrar Saida (Venda com Data)\n";
        cout << "0. Voltar ao Menu Principal\n";
        cout << "--------------------------------------------------\n";
        cout << "Escolha uma opcao: ";
        cin >> op;

        if (cin.fail()) {
            cin.clear();
            cin.ignore(10000, '\n');
            continue;
        }

        switch (op) {
            case 1: registrarMovimentacao(produtos, movimentacoes, true); break;
            case 2: registrarMovimentacao(produtos, movimentacoes, false); break;
            case 0: break;
            default: cout << "\nOpcao invalida.\n";
        }
        if (op != 0) pausar();
    } while (op != 0);
}

void menuConsultas(const vector<Produto>& produtos, const vector<Movimentacao>& movimentacoes) {
    long long op;
    do {
        cout << "\n==================================================\n";
        cout << "             CONSULTAS E RELATORIOS               \n";
        cout << "==================================================\n";
        cout << "1. Consultar Produto\n";
        cout << "2. Relatorio de Produtos Abaixo do Est. Minimo\n";
        cout << "3. Consultar Movimentacoes de um Periodo\n";
        cout << "4. Pesquisar Produtos pela Validade\n";
        cout << "0. Voltar ao Menu Principal\n";
        cout << "--------------------------------------------------\n";
        cout << "Escolha uma opcao: ";
        cin >> op;

        if (cin.fail()) {
            cin.clear();
            cin.ignore(10000, '\n');
            continue;
        }

        switch (op) {
            case 1: consultarProduto(produtos); break;
            case 2: relatorioEstoqueBaixo(produtos); break;
            case 3: relatorioMovimentacoesPeriodo(movimentacoes); break;
            case 4: pesquisarPorValidade(produtos); break;
            case 0: break;
            default: cout << "\nOpcao invalida.\n";
        }
        if (op != 0) pausar();
    } while (op != 0);
}