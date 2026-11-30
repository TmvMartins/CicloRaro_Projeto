"""Testes reais do CicloRaro usando servidor TCP e SQLite. Apenas Python stdlib."""
import os
import socket
import sqlite3
import subprocess
import sys
import tempfile
import time
import unittest
from pathlib import Path

BASE = Path(__file__).resolve().parent
EXE = BASE / ("cicloraro.exe" if os.name == "nt" else "cicloraro")


def pedir(porta: int, comando: str) -> str:
    with socket.create_connection(("127.0.0.1", porta), timeout=5) as conn:
        conn.settimeout(5)
        conn.sendall((comando + "\n").encode("utf-8"))
        chunks = []
        while True:
            chunk = conn.recv(8192)
            if not chunk:
                break
            chunks.append(chunk)
    return b"".join(chunks).decode("utf-8", errors="replace")


class TesteCicloRaro(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        if not EXE.exists():
            raise RuntimeError(f"Compile o CicloRaro primeiro: executavel ausente em {EXE}")
        cls.tmp = tempfile.TemporaryDirectory(prefix="teste_cicloraro_")
        cls.banco = str(Path(cls.tmp.name) / "teste.db")
        with socket.socket() as s:
            s.bind(("127.0.0.1", 0))
            cls.porta = s.getsockname()[1]
        cls.iniciar_servidor()

    @classmethod
    def iniciar_servidor(cls):
        cls.servidor = subprocess.Popen(
            [str(EXE), "servidor", str(cls.porta), cls.banco, "127.0.0.1"],
            stdout=subprocess.DEVNULL, stderr=subprocess.PIPE,
        )
        for _ in range(80):
            if cls.servidor.poll() is not None:
                raise RuntimeError("Servidor encerrou antes de iniciar")
            try:
                with socket.create_connection(("127.0.0.1", cls.porta), timeout=0.1):
                    return
            except OSError:
                time.sleep(0.05)
        raise RuntimeError("Servidor nao iniciou")

    @classmethod
    def parar_servidor(cls):
        cls.servidor.terminate()
        try:
            cls.servidor.communicate(timeout=3)
        except subprocess.TimeoutExpired:
            cls.servidor.kill()
            cls.servidor.communicate(timeout=3)

    @classmethod
    def tearDownClass(cls):
        cls.parar_servidor()
        cls.tmp.cleanup()

    def test_01_cadastro_e_consulta(self):
        r = pedir(self.porta, "CAD|CR-001|Motor eletrico|Motor com ima|12.5|Fornecedor teste|2026-11-04")
        self.assertIn("OK: Material CR-001", r)
        self.assertIn("CR-001", pedir(self.porta, "LIST"))
        self.assertIn("12.500 kg", pedir(self.porta, "BUSCAR|CR-001"))

    def test_02_validacoes(self):
        self.assertIn("ERRO: Identificador ja cadastrado", pedir(
            self.porta, "CAD|CR-001|Motor eletrico|Duplicado|1|Teste|2026-11-04"))
        self.assertIn("ERRO: Massa", pedir(
            self.porta, "CAD|CR-002|Motor eletrico|Invalido|-2|Teste|2026-11-04"))
        self.assertIn("ERRO: Dados", pedir(
            self.porta, "CAD|CR-003|Motor eletrico|Invalido|1|Teste|2026-02-30"))
        self.assertIn("ERRO: Dados", pedir(
            self.porta, "CAD|CR-003|Categoria invalida|Motor|1|Teste|2026-11-04"))
        self.assertIn("ERRO: Dados", pedir(
            self.porta, "CAD|CR-003|Motor eletrico||1|Teste|2026-11-04"))
        self.assertIn("ERRO: Dados", pedir(
            self.porta, "CAD|CR-003|Motor eletrico|Motor|1|Te|ste|2026-11-04"))
        self.assertIn("ERRO: Material nao encontrado", pedir(self.porta,"BUSCAR|CR-999"))

    def test_03_classificacao_situacao(self):
        self.assertIn("ERRO: Classifique", pedir(
            self.porta,"STATUS|CR-001|Aguardando destinacao"))
        self.assertIn("OK", pedir(self.porta,"STATUS|CR-001|Em triagem"))
        self.assertIn("OK", pedir(self.porta,
            "CLASS|CR-001|Potencial para terras raras"))
        self.assertIn("OK", pedir(self.porta,
            "STATUS|CR-001|Aguardando destinacao"))
        self.assertIn("Aguardando destinacao", pedir(self.porta,"BUSCAR|CR-001"))

    def test_04_encaminhamento_e_historico(self):
        self.assertIn("ERRO: Data do encaminhamento anterior", pedir(
            self.porta,"DEST|CR-001|Unidade destino|2026-11-03"))
        self.assertIn("OK", pedir(self.porta,
            "DEST|CR-001|Unidade especializada|2026-11-05"))
        self.assertIn("ERRO: Material ja encaminhado", pedir(self.porta,
            "DEST|CR-001|Outro destino|2026-11-06"))
        self.assertIn("ERRO: Material ja encaminhado", pedir(self.porta,
            "CLASS|CR-001|Reciclagem especializada"))
        r = pedir(self.porta,"HIST|CR-001")
        for evento in ("Cadastro", "Situacao", "Classificacao", "Encaminhamento"):
            self.assertIn(evento, r)
        self.assertIn("Unidade especializada", pedir(self.porta,"BUSCAR|CR-001"))

    def test_05_relatorios_banco_persistencia_e_rede(self):
        self.assertIn("OK", pedir(self.porta,
            "CAD|CR-004|Ima industrial|Ima usado|3.5|Fornecedor B|2026-11-04"))
        rel = pedir(self.porta,"REL|CATEGORIA")
        self.assertIn("Motor eletrico", rel)
        self.assertIn("Ima industrial", rel)
        self.assertIn("Massa total: 16.000 kg", rel)
        rel = pedir(self.porta,"REL|SITUACAO")
        self.assertIn("Encaminhado", rel)
        self.assertIn("Recebido", rel)
        self.parar_servidor()
        with sqlite3.connect(self.banco) as db:
            self.assertEqual(2, db.execute("SELECT COUNT(*) FROM materiais").fetchone()[0])
            self.assertEqual(1, db.execute("SELECT COUNT(*) FROM destinacoes").fetchone()[0])
            self.assertEqual(1, db.execute(
                "SELECT COUNT(*) FROM destinacoes WHERE material_id='CR-001'"
            ).fetchone()[0])
            self.assertEqual(5, db.execute(
                "SELECT COUNT(*) FROM movimentacoes WHERE material_id='CR-001'"
            ).fetchone()[0])
        self.iniciar_servidor()
        self.assertIn("CR-001", pedir(self.porta,"LIST"))
        self.assertIn("CR-004", pedir(self.porta,"LIST"))


if __name__ == "__main__":
    unittest.main(verbosity=2)
