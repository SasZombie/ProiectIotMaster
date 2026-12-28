export type Status = 
| "DEAD"
| "WARNING"
| "ACTIVE"
| "UNKNOWN"

export interface Device
{
    identifier: string
    recivedData: MqttRecivedData
}

export interface MqttRecivedData
{
    topic: string,
    mqttData: RecivedData,
    date: Date
}

export interface RecivedData
{
    status: Status,
    temperatureC: number,
    heatIndex: number,
    humidity: number,
    numberOfMessages: number,
    messages: RecivedMessages[]
}   

export interface RecivedMessages
{
    messageLength: number,
    message: string,
}
