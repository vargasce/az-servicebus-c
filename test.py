# test_topic.py
# from azure.servicebus import ServiceBusClient, ServiceBusMessage

#CONNECTION_STR = ""
#TOPIC_NAME = "liquidacion"

#try:
#    with ServiceBusClient.from_connection_string(CONNECTION_STR) as client:
#        sender = client.get_topic_sender(topic_name=TOPIC_NAME)  # ← ¡get_topic_sender!
#        message = ServiceBusMessage("Prueba a topic desde Python")
#        sender.send_messages(message)
#        print("✅ Mensaje enviado al TOPIC con éxito")
#except Exception as e:
#    print(f"❌ Error: {e}")
