package com.example.homesec.controller.model;

import lombok.*;

@AllArgsConstructor
@NoArgsConstructor
@Getter
@Setter
@Builder
public class SensorTelemetryDTO {

    private String licence;
    private Integer sensorType;
    private Float temperature;
    private Integer humidity;
    private String dht_valid;
    private Integer light_val;
    private Integer mq7_val;
}
