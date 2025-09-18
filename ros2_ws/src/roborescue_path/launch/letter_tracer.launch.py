from launch import LaunchDescription
from launch_ros.actions import Node

def generate_launch_description():
    return LaunchDescription([
        Node(
            package='roborescue_path',
            executable='letter_tracer',
            name='letter_tracer',
            output='screen',
            parameters=[{
                'word': 'ROBORESCUE',
                'linear_speed': 1.2,
                'angular_speed': 1.0,
                'scale': 1.0,
                'letter_spacing': 1.2,
                'segment_pause': 0.1,
                'loop': False,
            }]
        )
    ])
