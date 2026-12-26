export interface Device
{
    id: number,
    name: string
    message: Message,
    isActive: boolean,
    status: Status
}

export interface RawDeviceData
{
    topic: string,
    message: string,
    date: Date
}

interface Message
{
    messageString: string
}

export type Status = 
| "DEAD"
| "WARNING"
| "ACTIVE"
| "UNKNOWN"


export interface MqttRecivedData
{
    topic: string,
    recivedData: RecivedData,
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
