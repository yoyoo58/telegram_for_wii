from telethon.sync import TelegramClient, events
from telethon.tl.functions.contacts import GetContactsRequest
import os
from pathlib import Path
from dotenv import load_dotenv

load_dotenv(Path(__file__).with_name(".env"))

API_ID = int(os.environ["TG_API_ID"])
API_HASH = os.environ["TG_API_HASH"]

def get_id_by_name(client, name):
    dialogs = client.get_dialogs()
    for d in dialogs:
        if d.name == name:
            return d.id
    return 0

def get_contacts():
    with TelegramClient('name', API_ID, API_HASH) as client:
        return client(GetContactsRequest(hash=0))


def send_message(name, message):
    with TelegramClient('name', API_ID, API_HASH) as client:
        if name == 'me':
            client.send_message('me', str(message))
            return True
        d_id = get_id_by_name(client, name)
        if d_id != 0:
            client.send_message(d_id, str(message))
            return True
        return False

def get_dialogs():
    with TelegramClient('name', API_ID, API_HASH) as client:
        return client.get_dialogs()

